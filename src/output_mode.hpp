#pragma once

enum class OutputMode { human, json, llm };

inline OutputMode& global_output_mode() {
    static OutputMode mode = OutputMode::human;
    return mode;
}

inline bool is_json_mode() { return global_output_mode() == OutputMode::json; }
inline bool is_llm_mode() { return global_output_mode() == OutputMode::llm; }
inline bool is_human_mode() { return global_output_mode() == OutputMode::human; }
