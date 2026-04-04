# notion-cli — Instructions for AI Agents

> Compatible with: OpenAI Codex, Claude Code, Cursor, and any agent that reads AGENTS.md

This repository contains `notion-cli`, a C++23 Notion API client. You can use it to read tasks, update statuses, and manage the user's Notion workspace.

## Setup (first run only)

Check if the tool is configured:
1. Does `.notion/config` exist? If not → run onboarding.
2. Is `NOTION_INTERNAL_INTEGRATION_SECRET` in `.env`? If not → run onboarding.

### Onboarding

Tell the user:

```
I can connect to your Notion workspace to manage tasks automatically.

To set up:
1. Go to https://www.notion.so/profile/integrations
2. Create a new integration → copy the secret
3. Enable ALL capabilities: click integration → Capabilities → enable Read/Update/Insert content + Read/Insert comments
4. Add to .env file: NOTION_INTERNAL_INTEGRATION_SECRET=ntn_YOUR_TOKEN
5. In Notion, share your pages with the integration (... → Add connections)

⚠️ DO NOT TYPE THE TOKEN IN THE TERMINAL. Put it in .env only.

How often should I check Notion?
A) Every request — always fresh, slightly slower
B) Once per session — recommended, good balance
C) Manual — only when you ask

Default: B
```

After confirmation, create `.notion/config`:
```
database_tasks=<database-id>
sync=per-session
```

## Task Workflow

### Reading tasks
```bash
notion-cli stats <db-id> -g Status          # overview
notion-cli find <db-id> "status:In progress" # current work
notion-cli find <db-id> "priority:Urgent"    # urgent items
notion-cli page get <page-id>                # full details
```

### Updating tasks
```bash
# Mark as in progress
notion-cli page update <id> '{"Status":{"status":{"name":"In progress"}}}'

# Mark as done
notion-cli page update <id> '{"Status":{"status":{"name":"Done"}}}'
```

### Creating tasks
```bash
notion-cli db add <db-id> '{"Task":{"title":[{"text":{"content":"New task"}}]},"Priority":{"select":{"name":"High"}}}'
```

## Building

```bash
# Option 1: Conan + CMake
pip install conan
conan install . --output-folder=build --build=missing
cmake --preset conan-release
cmake --build --preset conan-release

# Option 2: Make
make
```

## All Commands

me, search, tree, page (get/create/update/append/archive/unarchive), db (get/create/update/query/list/add), block (list/get/update/delete), comment (list/add), export (page/db), import (file/db-file/dir), batch, stats, validate, find, inspect (db/page), bulk (update/archive)

## Rules

- Never expose the Notion token in output
- Always inform user before modifying Notion data
- Check Notion at session start (unless sync=manual)
- Update task status when starting and finishing work
