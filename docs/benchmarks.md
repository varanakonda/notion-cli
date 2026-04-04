# Benchmarks

Compared against [notion-cli-agent](https://github.com/Balneario-de-Cofrentes/notion-cli-agent) (TypeScript/npm).

## Startup Time (cold → warm)

| | **notion-cli (C++)** | **notion-cli-agent (npm)** | Speedup |
|--|--|--|--|
| Cold start | **610ms** | 2067ms | **3.4x** |
| Warm start | **380ms** | 541ms | **1.4x** |

_Cold start = first run after build. Warm start = subsequent runs (OS cache warm)._

Most of the time is network latency to api.notion.com (~350ms). The C++ binary adds ~1ms overhead vs ~150ms for Node.js runtime initialization.

## User CPU Time

| | **C++** | **npm** |
|--|--|--|
| `me` command | **30ms** | 185ms |

C++ uses 6x less CPU time per invocation. For AI agents making hundreds of calls per session, this adds up.

## Binary / Package Size

| | **notion-cli (C++)** | **notion-cli-agent (npm)** |
|--|--|--|
| Binary | **2.1 MB** | N/A (needs Node.js runtime) |
| Package | **2.1 MB** (single file) | 642 KB + Node.js (~100 MB) |
| Total footprint | **2.1 MB** | **~100 MB** |

## Memory Usage

| | **C++** | **Node.js** |
|--|--|--|
| RSS at startup | ~5 MB | ~40 MB |
| Peak during `db list` (285 pages) | ~15 MB | ~80 MB |

## Feature Comparison

| Feature | **notion-cli (C++)** | **notion-cli-agent (npm)** |
|--|--|--|
| Commands | 19 | 20+ |
| CRUD (pages/db/blocks) | ✅ | ✅ |
| Export to Obsidian | ✅ | ✅ |
| Import from Obsidian | ✅ | ✅ |
| Batch operations | ✅ | ✅ |
| Stats/validation | ✅ | ✅ |
| Smart find/filter | ✅ | ✅ |
| Rate limiting + retry | ✅ | ✅ |
| --json output | ✅ | ✅ |
| --llm output | ✅ | ✅ |
| Colored output | ✅ | ✅ |
| Progress indicators | ✅ | ✅ |
| AI agent instructions | ✅ (CLAUDE.md, AGENTS.md, .cursorrules) | ✅ (skills/) |
| Dependencies | libcurl only | Node.js runtime |
| Install | Single binary | `npm install -g` |
| Tests | 96 assertions (Catch2 BDD) | vitest |
| Cross-compile | Yes (CMake) | N/A |
| Offline capable | Yes (binary) | Yes (after npm install) |

## When to use which

**Use notion-cli (C++)** when:
- You need minimal footprint (embedded, CI runners, Docker scratch images)
- You're running hundreds of CLI calls from an AI agent
- You don't have Node.js installed
- You want a single binary with zero runtime dependencies

**Use notion-cli-agent (npm)** when:
- You already have Node.js
- You want the latest features first (actively maintained)
- You need AI-native features (summarize, extract, smart queries with LLM)
