#include "client.hpp"

#ifdef USE_CURL_BACKEND
#include <curl/curl.h>
#else
#define CPPHTTPLIB_OPENSSL_SUPPORT
#include <httplib.h>
#endif

#include <format>
#include <thread>
#include <chrono>
#include <deque>
#include <mutex>
#include <filesystem>

// ── Rate Limiter (3 req/s, Notion API limit) ──
class RateLimiter {
    std::deque<std::chrono::steady_clock::time_point> timestamps_;
    std::mutex mtx_;
    int max_per_sec_;
public:
    explicit RateLimiter(int rps = 3) : max_per_sec_(rps) {}

    void wait() {
        std::lock_guard lock(mtx_);
        auto now = std::chrono::steady_clock::now();
        // Remove timestamps older than 1 second
        while (!timestamps_.empty() && (now - timestamps_.front()) > std::chrono::seconds(1))
            timestamps_.pop_front();
        if (static_cast<int>(timestamps_.size()) >= max_per_sec_) {
            auto wait_until = timestamps_.front() + std::chrono::seconds(1);
            auto wait_ms = std::chrono::duration_cast<std::chrono::milliseconds>(wait_until - now);
            if (wait_ms.count() > 0)
                std::this_thread::sleep_for(wait_ms);
        }
        timestamps_.push_back(std::chrono::steady_clock::now());
    }
};

static constexpr int MAX_RETRIES = 3;
static constexpr int RETRY_BASE_MS = 500;

struct NotionClient::Impl {
#ifdef USE_CURL_BACKEND
    std::string token;
    std::string version;

    mutable RateLimiter limiter{3};

    Impl(std::string t, std::string v) : token(std::move(t)), version(std::move(v)) {
        curl_global_init(CURL_GLOBAL_DEFAULT);
    }
    ~Impl() { curl_global_cleanup(); }

    struct Buffer { std::string data; };
    static size_t write_cb(void* p, size_t sz, size_t n, void* ud) {
        static_cast<Buffer*>(ud)->data.append(static_cast<char*>(p), sz * n);
        return sz * n;
    }

    Result<json> request(const std::string& method, const std::string& path, const std::string& body = {}) const {
        for (int attempt = 0; attempt <= MAX_RETRIES; attempt++) {
            limiter.wait();
            auto result = do_request(method, path, body);
            if (result.has_value()) return result;
            // Retry on 429 (rate limit) and 5xx (server error)
            auto& err = result.error();
            bool retryable = err.find("HTTP 429") != std::string::npos ||
                             err.find("HTTP 502") != std::string::npos ||
                             err.find("HTTP 503") != std::string::npos;
            if (!retryable || attempt == MAX_RETRIES) return result;
            auto delay = RETRY_BASE_MS * (1 << attempt); // exponential backoff
            std::this_thread::sleep_for(std::chrono::milliseconds(delay));
        }
        return std::unexpected("max retries exceeded");
    }

    Result<json> do_request(const std::string& method, const std::string& path, const std::string& body = {}) const {
        auto url = std::format("https://api.notion.com/v1{}", path);
        auto* c = curl_easy_init();
        if (!c) return std::unexpected("curl_easy_init failed");

        Buffer buf;
        curl_easy_setopt(c, CURLOPT_URL, url.c_str());
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, write_cb);
        curl_easy_setopt(c, CURLOPT_WRITEDATA, &buf);
        curl_easy_setopt(c, CURLOPT_TIMEOUT, 30L);
        curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 2L);
        // CA bundle: env > auto-detect next to binary > system default
        if (auto ca = std::getenv("CURL_CA_BUNDLE"); ca) {
            curl_easy_setopt(c, CURLOPT_CAINFO, ca);
        }
#ifdef _WIN32
        else {
            // Windows/MinGW: try curl-ca-bundle.crt next to the executable
            // or in common locations
            static const std::string ca_paths[] = {
                "curl-ca-bundle.crt",
                "C:/CTOOLS/curl64/curl-8.12.1_1-win64-mingw/bin/curl-ca-bundle.crt",
            };
            for (const auto& p : ca_paths) {
                if (std::filesystem::exists(p)) {
                    curl_easy_setopt(c, CURLOPT_CAINFO, p.c_str());
                    break;
                }
            }
        }
#endif

        if (method == "POST") curl_easy_setopt(c, CURLOPT_POST, 1L);
        else if (method != "GET") curl_easy_setopt(c, CURLOPT_CUSTOMREQUEST, method.c_str());
        if (!body.empty()) curl_easy_setopt(c, CURLOPT_POSTFIELDS, body.c_str());

        auto auth = std::format("Authorization: Bearer {}", token);
        auto ver = std::format("Notion-Version: {}", version);
        curl_slist* h = nullptr;
        h = curl_slist_append(h, "Accept: application/json");
        if (!body.empty()) h = curl_slist_append(h, "Content-Type: application/json");
        h = curl_slist_append(h, auth.c_str());
        h = curl_slist_append(h, ver.c_str());
        curl_easy_setopt(c, CURLOPT_HTTPHEADER, h);

        auto res = curl_easy_perform(c);
        long status = 0;
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &status);
        curl_slist_free_all(h);
        curl_easy_cleanup(c);

        if (res != CURLE_OK)
            return std::unexpected(std::format("curl: {}", curl_easy_strerror(res)));

        auto j = json::parse(buf.data, nullptr, false);
        if (status >= 400) {
            auto msg = j.is_object() ? j.value("message", buf.data) : buf.data;
            return std::unexpected(std::format("HTTP {} {} {}: {}", status, method, path, msg));
        }
        return j.is_discarded() ? json::object() : j;
    }
#else
    httplib::Client cli;
    httplib::Headers headers;

    Impl(std::string token, std::string version) : cli("https://api.notion.com") {
        cli.set_connection_timeout(10);
        cli.set_read_timeout(30);
        headers = {
            {"Authorization", std::format("Bearer {}", token)},
            {"Notion-Version", std::move(version)},
            {"Content-Type", "application/json"},
            {"Accept", "application/json"},
        };
    }

    Result<json> request(const std::string& method, const std::string& path, const std::string& body = {}) const {
        auto full_path = std::format("/v1{}", path);
        httplib::Result res = [&]() {
            if (method == "GET") return cli.Get(full_path, headers);
            if (method == "POST") return cli.Post(full_path, headers, body, "application/json");
            if (method == "PATCH") return cli.Patch(full_path, headers, body, "application/json");
            return cli.Delete(full_path, headers);
        }();

        if (!res) return std::unexpected(std::format("Connection failed: {} {}", method, path));

        auto j = json::parse(res->body, nullptr, false);
        if (res->status >= 400) {
            auto msg = j.is_object() ? j.value("message", res->body) : res->body;
            return std::unexpected(std::format("HTTP {} {} {}: {}", res->status, method, path, msg));
        }
        return j.is_discarded() ? json::object() : j;
    }
#endif
};

NotionClient::NotionClient(std::string token, std::string version)
    : impl_(std::make_unique<Impl>(std::move(token), std::move(version))) {}

NotionClient::~NotionClient() = default;

Result<json> NotionClient::get(const std::string& path) const { return impl_->request("GET", path); }
Result<json> NotionClient::post(const std::string& path, const json& body) const { return impl_->request("POST", path, body.dump()); }
Result<json> NotionClient::patch(const std::string& path, const json& body) const { return impl_->request("PATCH", path, body.dump()); }

// Helper: convert Result<json> to Result<T>
template<typename T>
static Result<T> as(Result<json>&& r) {
    if (!r) return std::unexpected(r.error());
    return r->get<T>();
}

// ── Auth ──
Result<User> NotionClient::me() const {
    return as<User>(get("/users/me"));
}

// ── Search ──
Result<Paginated<json>> NotionClient::search(const std::string& query, std::optional<std::string> filter_type,
                                              uint32_t page_size, std::optional<std::string> cursor) const {
    json body = {{"query", query}, {"page_size", page_size}};
    if (filter_type) body["filter"] = {{"value", *filter_type}, {"property", "object"}};
    if (cursor) body["start_cursor"] = *cursor;
    return as<Paginated<json>>(post("/search", body));
}

// ── Pages ──
Result<Page> NotionClient::get_page(const std::string& id) const {
    return as<Page>(get(std::format("/pages/{}", id)));
}

Result<Page> NotionClient::create_page(const std::string& parent_id, const std::string& title, const json& children) const {
    json body = {{"parent", {{"page_id", parent_id}}}, {"properties", {{"title", {{"title", {{{"text", {{"content", title}}}}}}}}}}};
    if (!children.is_null()) body["children"] = children;
    return as<Page>(post("/pages", body));
}

Result<Page> NotionClient::update_page(const std::string& id, const json& properties) const {
    return as<Page>(patch(std::format("/pages/{}", id), {{"properties", properties}}));
}

Result<Page> NotionClient::archive_page(const std::string& id, bool archived) const {
    return as<Page>(patch(std::format("/pages/{}", id), {{"archived", archived}}));
}

// ── Databases (API 2025-09-03: data_sources model) ──

// Resolve database ID → data_source ID
Result<std::string> NotionClient::resolve_data_source(const std::string& db_id) const {
    auto res = get(std::format("/databases/{}", db_id));
    if (!res) return std::unexpected(res.error());
    auto& ds = (*res)["data_sources"];
    if (!ds.is_array() || ds.empty()) return std::unexpected("No data_sources in database");
    return ds[0].value("id", "");
}

Result<json> NotionClient::get_database(const std::string& id) const {
    // First resolve to data_source, then fetch properties from there
    auto ds_id = resolve_data_source(id);
    if (!ds_id) return std::unexpected(ds_id.error());
    return get(std::format("/data_sources/{}", *ds_id));
}

Result<json> NotionClient::create_database(const std::string& parent_id, const std::string& title, const json& properties) const {
    return post("/databases", {{"parent", {{"type","page_id"},{"page_id",parent_id}}}, {"title", {{{"type","text"},{"text",{{"content",title}}}}}}, {"properties", properties}});
}

Result<json> NotionClient::update_database(const std::string& id, const json& updates) const {
    return patch(std::format("/databases/{}", id), updates);
}

Result<Paginated<Page>> NotionClient::query_database(const std::string& id, const json& filter, const json& sorts,
                                                      uint32_t page_size, std::optional<std::string> cursor) const {
    // Resolve to data_source for query
    auto ds_id = resolve_data_source(id);
    if (!ds_id) return std::unexpected(ds_id.error());

    json body = {{"page_size", page_size}};
    if (!filter.is_null()) body["filter"] = filter;
    if (!sorts.is_null()) body["sorts"] = sorts;
    if (cursor) body["start_cursor"] = *cursor;
    return as<Paginated<Page>>(post(std::format("/data_sources/{}/query", *ds_id), body));
}

Result<std::vector<Page>> NotionClient::query_database_all(const std::string& id, const json& filter, const json& sorts) const {
    std::vector<Page> all;
    std::optional<std::string> cur;
    for (;;) {
        auto res = query_database(id, filter, sorts, 100, cur);
        if (!res) return std::unexpected(res.error());
        all.insert(all.end(), std::make_move_iterator(res->results.begin()), std::make_move_iterator(res->results.end()));
        if (!res->has_more) break;
        cur = res->next_cursor;
    }
    return all;
}

Result<Page> NotionClient::create_db_page(const std::string& db_id, const json& properties, const json& children) const {
    auto ds_id = resolve_data_source(db_id);
    if (!ds_id) return std::unexpected(ds_id.error());
    json body = {{"parent", {{"data_source_id", *ds_id}}}, {"properties", properties}};
    if (!children.is_null()) body["children"] = children;
    return as<Page>(post("/pages", body));
}

// ── Blocks ──
Result<json> NotionClient::get_block(const std::string& id) const { return get(std::format("/blocks/{}", id)); }

Result<Paginated<json>> NotionClient::get_block_children(const std::string& id, uint32_t page_size, std::optional<std::string> cursor) const {
    auto path = std::format("/blocks/{}/children?page_size={}", id, page_size);
    if (cursor) path += std::format("&start_cursor={}", *cursor);
    return as<Paginated<json>>(get(path));
}

Result<std::vector<json>> NotionClient::get_all_children(const std::string& id) const {
    std::vector<json> all;
    std::optional<std::string> cur;
    for (;;) {
        auto res = get_block_children(id, 100, cur);
        if (!res) return std::unexpected(res.error());
        all.insert(all.end(), std::make_move_iterator(res->results.begin()), std::make_move_iterator(res->results.end()));
        if (!res->has_more) break;
        cur = res->next_cursor;
    }
    return all;
}

Result<json> NotionClient::append_blocks(const std::string& id, const json& children) const {
    return patch(std::format("/blocks/{}/children", id), {{"children", children}});
}

Result<json> NotionClient::update_block(const std::string& id, const json& updates) const {
    return patch(std::format("/blocks/{}", id), updates);
}

Result<json> NotionClient::delete_block(const std::string& id) const {
    return patch(std::format("/blocks/{}", id), {{"archived", true}});
}

// ── Comments ──
Result<Paginated<json>> NotionClient::get_comments(const std::string& id) const {
    return as<Paginated<json>>(get(std::format("/comments?block_id={}&page_size=100", id)));
}

Result<json> NotionClient::create_comment(const std::string& page_id, const std::string& text) const {
    return post("/comments", {{"parent", {{"page_id", page_id}}}, {"rich_text", {{{"text", {{"content", text}}}}}}});
}
