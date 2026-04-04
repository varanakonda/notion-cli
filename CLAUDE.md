# notion-cli — Instructions for Claude Code

You have access to `notion-cli`, a native C++23 Notion API client in this repository.

## First Session Setup

On your FIRST interaction with the user in this repo, do the following:

1. Check if `.notion/config` exists. If not — run the onboarding below.
2. Check if `NOTION_INTERNAL_INTEGRATION_SECRET` is set in `.env`. If not — run the onboarding below.

### Onboarding (only if not configured)

Say this to the user:

---``

I can connect to your Notion workspace to read tasks, update statuses, and sync your work automatically.

**To set this up, I need a Notion Integration Token:**

1. Go to https://www.notion.so/profile/integrations
2. Click "New integration" → give it a name → copy the "Internal Integration Secret"
3. Enable **all capabilities**: https://www.notion.so/profile/integrations → click your integration → **Capabilities** → enable: Read content, Update content, Insert content, **Read comments**, **Insert comments**
4. Open `.env` in this repo and add: `NOTION_INTERNAL_INTEGRATION_SECRET=ntn_YOUR_TOKEN`

⚠️ **DO NOT paste the token directly in the terminal. Add it to the `.env` file only.**

5. In Notion, open each page/database you want me to access → click "..." → "Add connections" → select your integration.

**How often should I sync with Notion?**

- **A) Every request** — I check Notion before every task. Always up-to-date but slower. Good for active sprints.
- **B) Once per session** (recommended) — I read Notion at the start of our conversation. Fast, fresh enough for most work.
- **C) Manual only** — I only check Notion when you explicitly ask. Fastest, but you manage sync yourself.

Which do you prefer? (default: B)

---

After the user responds, create `.notion/config`:
```
database_tasks=<ask user for their Tasks database ID, or help them find it>
sync=per-session|per-request|manual
```

## Every Session Workflow

Based on `sync` setting in `.notion/config`:

### If sync=per-session
At the START of each conversation:
1. Run: `notion-cli stats <database_tasks> -g Status`
2. Run: `notion-cli find <database_tasks> "status:In progress"`
3. Tell the user what's in progress and what needs attention.

### If sync=per-request
Before each task, run the above commands.

### If sync=manual
Only check Notion when user says "check notion", "what tasks", "sync", etc.

## During Work

- When you START working on a task, update its status:
  `notion-cli page update <page-id> '{"Status":{"status":{"name":"In progress"}}}'`

- When you FINISH a task, update its status:
  `notion-cli page update <page-id> '{"Status":{"status":{"name":"Done"}}}'`

- To find a task by name:
  `notion-cli find <database_tasks> "keyword"`

- To see full task details:
  `notion-cli page get <page-id>`

## Available Commands

```
notion-cli me                              # verify connection
notion-cli search "query"                  # search workspace
notion-cli stats <db> -g <property>        # breakdown with charts
notion-cli find <db> "status:X priority:Y" # smart query
notion-cli validate <db>                   # health check
notion-cli inspect db <db>                 # show schema
notion-cli page get/create/update/archive  # page CRUD
notion-cli db query/list/add               # database ops
notion-cli block list/get/update/delete    # content blocks
notion-cli export page/db -o <dir>         # export to markdown
notion-cli import file/dir <target>        # import from markdown
notion-cli batch --file ops.json           # bulk operations
notion-cli tree <id> -d <depth>            # workspace tree
```

## Building

```bash
# With Conan (recommended)
conan install . --output-folder=build --build=missing
cmake --preset conan-release
cmake --build --preset conan-release

# With Make (auto-downloads deps)
make

# Add to PATH (do once)
echo 'export PATH="/path/to/notion-cli/build/build/Release:$PATH"' >> ~/.bashrc
source ~/.bashrc
```

Binary: `./build/build/Release/notion-cli` or `./notion-cli` (if in PATH)

## Important

- NEVER paste or log the Notion token in terminal output
- NEVER modify Notion pages without the user knowing what you're doing
- Always tell the user BEFORE updating task status
- If a command fails, show the error and suggest fixes
- Token should already be in `.env` or shell environment. Just call `notion-cli <command>` directly — no need to export tokens or set PATH inline
- NEVER test write operations (page append, comment add, page update, db add) on real tasks or pages. Create a temp sandbox page first (`notion-cli page create <root> "TEST — delete me"`), test on it, then archive it. Notion API has no delete-comment endpoint — garbage comments on real pages are permanent.
