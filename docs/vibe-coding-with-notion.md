# Vibe Coding with Notion: How AI Agents + notion-cli Supercharge Your Dev Workflow

> Your AI agent (Claude Code, Cursor, Codex) is powerful — but it forgets everything between sessions. Notion is its persistent brain. notion-cli is how they talk.

## The Problem with AI-Only Development

You open Claude Code / Cursor. You start coding. The AI helps you build features, fix bugs, write tests. Life is good.

Then you close the session.

Next day, you open a new session. The AI has no idea what you did yesterday. It doesn't know:
- What tasks are in progress
- What architectural decisions were made
- What bugs were found and not yet fixed
- What the priority order is
- What you promised the client by Friday

You end up re-explaining context every single time. Or worse — the AI starts working on something you already finished.

## The Solution: Notion as AI's Persistent Memory

Notion becomes the **single source of truth** that survives between AI sessions:

```
You (human)  ←→  AI Agent  ←→  Notion (via notion-cli)
                    ↑
              reads tasks, updates status,
              logs decisions, checks priorities
```

### What to Store in Notion

| What | Why | Notion Feature |
|------|-----|---------------|
| **Tasks & priorities** | AI reads what to work on next | Database with Status, Priority, Estimate |
| **Architecture decisions** | AI doesn't re-invent what was already decided | Pages with ADR format |
| **Bug reports** | AI checks known issues before debugging | Database with reproduction steps |
| **Sprint goals** | AI aligns work with deadlines | Database with due dates |
| **API contracts** | AI generates correct code first time | Pages with OpenAPI specs |
| **Meeting notes** | AI knows what was discussed with stakeholders | Pages with action items |
| **Code review feedback** | AI applies feedback patterns across codebase | Comments on task pages |
| **Tech debt log** | AI can fix tech debt when blocked on main task | Database with severity |

## Setup (5 minutes)

### 1. Create Your Workspace

In Notion, create a database called "Tasks" with these properties:

| Property | Type | Values |
|----------|------|--------|
| Task | Title | — |
| Status | Status | Not started, In progress, Done |
| Priority | Select | Urgent, High, Medium, Low |
| Type | Select | Feature, Bug, Refactor, Research, DevOps |
| Estimate | Select | XS (1h), S (half-day), M (1 day), L (2-3 days), XL (1 week) |
| Layer | Multi-select | Backend, Frontend, DevOps, QA |
| Sprint | Select | Current sprint name |

### 2. Create a Notion Integration

1. Go to https://www.notion.so/profile/integrations
2. Click "New integration" → name it (e.g., "Dev Agent")
3. Enable ALL capabilities: Read + Update + Insert content, Read + Insert comments
4. Copy the secret token
5. Share your workspace pages with the integration (... → Add connections)

### 3. Install notion-cli

```bash
# Download (no build needed)
curl -L https://github.com/varanakonda/notion-cli/releases/latest/download/notion-cli-linux-amd64 -o notion-cli
chmod +x notion-cli
sudo mv notion-cli /usr/local/bin/

# Set token
echo 'NOTION_INTERNAL_INTEGRATION_SECRET=ntn_YOUR_TOKEN' >> .env

# Verify
notion-cli me
```

### 4. Configure Your AI Agent

Add to your project's `CLAUDE.md` / `.cursorrules` / `AGENTS.md`:

```markdown
## Task Management

You have access to `notion-cli` for managing tasks in Notion.

### Every Session
1. Check current tasks: `notion-cli find <db-id> "status:In progress"`
2. See what's next: `notion-cli find <db-id> "status:Not started priority:Urgent"`

### When Starting a Task
1. Update status: `notion-cli page update <page-id> '{"Status":{"status":{"name":"In progress"}}}'`

### When Finishing a Task
1. Update status: `notion-cli page update <page-id> '{"Status":{"status":{"name":"Done"}}}'`
2. Add a comment with what was done: `notion-cli comment add <page-id> "Implemented X, tests passing"`

### When You Find a Bug
1. Create a task: `notion-cli db add <db-id> '{"Task":{"title":[{"text":{"content":"Bug: description"}}]},"Type":{"select":{"name":"Bug"}},"Priority":{"select":{"name":"High"}}}'`

### When Blocked
1. Check other tasks: `notion-cli find <db-id> "status:Not started"`
2. Pick something unblocked and work on that

Database ID: <your-database-id>
```

## Real Workflows

### Workflow 1: Morning Standup with AI

```bash
# AI runs this at the start of every session:
notion-cli stats <db-id> -g Status
notion-cli find <db-id> "status:In progress"

# AI reports:
# "You have 3 tasks in progress:
#   1. Auth middleware refactor (High)
#   2. Fix payment webhook (Urgent)  
#   3. Add dark mode toggle (Medium)
# 
# Recommendation: finish #2 first (Urgent), then #1."
```

### Workflow 2: AI Picks Its Own Tasks

```bash
# In CLAUDE.md:
# "If the user doesn't specify a task, pick the highest priority 
#  Not Started task and start working on it."

notion-cli find <db-id> "status:Not started priority:Urgent" -l 1
# → picks task, updates status, starts coding
```

### Workflow 3: Bug Triage

```bash
# AI finds a bug while coding
notion-cli db add <db-id> '{"Task":{"title":[{"text":{"content":"Bug: null pointer in auth middleware when token expired"}}]},"Type":{"select":{"name":"Bug"}},"Priority":{"select":{"name":"High"}},"Status":{"status":{"name":"Not started"}}}'

# AI adds detail as a comment
notion-cli comment add <page-id> "Found while refactoring auth flow. Happens when JWT exp < now but refresh token is valid. Needs try/catch around token.verify() in middleware.ts:42"
```

### Workflow 4: Architecture Decision Log

```bash
# AI makes a design decision — log it so future sessions know
notion-cli page create <parent-id> "ADR: Use Zustand over Redux"
notion-cli page append <page-id> "## Context
We need client-side state management for the dashboard.

## Decision
Use Zustand instead of Redux.

## Reasons
- Less boilerplate (no action creators, reducers, selectors)
- Better TypeScript support
- Smaller bundle size (1KB vs 7KB)
- Our state is simple — no need for Redux middleware"
```

### Workflow 5: Sprint Planning

```bash
# See what's left in current sprint
notion-cli find <db-id> "sprint:Sprint_23 status:Not started"

# Check velocity — how much was done
notion-cli find <db-id> "sprint:Sprint_22 status:Done" --json | jq length
# → 14 tasks done last sprint

# Bulk move unfinished tasks to next sprint
notion-cli bulk update <db-id> -w "sprint=Sprint_22" -s '{"Sprint":{"select":{"name":"Sprint 23"}}}'
```

### Workflow 6: Export for Offline / Obsidian

```bash
# Backup entire project knowledge to git
notion-cli export db <db-id> -o ./docs/notion-backup/
git add docs/notion-backup/ && git commit -m "backup: notion snapshot"

# Now AI can read these files even without API access
```

### Workflow 7: Multi-Agent Coordination

```bash
# Agent A works on backend, Agent B on frontend
# Both read from the same Notion database

# Agent A finishes API endpoint:
notion-cli page update <task-id> '{"Status":{"status":{"name":"Done"}}}'
notion-cli comment add <task-id> "API endpoint ready: POST /api/v1/users, returns {id, name, email}"

# Agent B reads the comment before implementing the frontend:
notion-cli comment list <task-id>
# → sees API contract, implements correctly
```

## Why Not Just Use AI Memory?

| | AI Memory (context) | Notion |
|---|---|---|
| Survives between sessions | No | Yes |
| Shared between agents | No | Yes |
| Queryable / filterable | No | Yes |
| Human-readable dashboard | No | Yes |
| Version history | No | Yes |
| Works offline (exported) | No | Yes (with export) |
| Priority ordering | No | Yes |
| Due dates / sprints | No | Yes |
| Comments / discussion | No | Yes |

## Tips

1. **Start small** — just Tasks database + Status + Priority. Add more properties as needed.
2. **Let the AI manage its own tasks** — tell it to create subtasks when breaking down work.
3. **Review in Notion UI** — the AI writes, you review in Notion's board/timeline view.
4. **Use comments as communication** — between you and AI, or between multiple AI agents.
5. **Export weekly** — `notion-cli export db` creates a git-friendly backup.
6. **Don't over-structure** — Notion is flexible. Start loose, tighten when patterns emerge.
