# Vibe Coding with Notion: AI Agent + notion-cli Workflow Guide

> "Vibe coding is managing the world's most capable intern who has zero context and makes wild assumptions without explicit instructions." — [Softr, 2026](https://www.softr.io/blog/vibe-coding-best-practices)

## The Problem

You fire up Claude Code / Cursor / Codex. You build features all day. Then you close the session.

Next day: the AI has **zero context**. It doesn't know what you did, what's in progress, what was decided, or what's urgent. You re-explain everything. Again.

Notion [MCP](https://developers.notion.com/docs/mcp) exists but it's slow (2-5s per call) and [drops connections randomly](https://www.notion.com/help/notion-mcp). notion-cli is a native binary — ~600ms, never crashes, no server to maintain.

## What This Solves

| Without Notion | With Notion + notion-cli |
|---|---|
| AI forgets between sessions | Tasks, decisions, bugs persist forever |
| You re-explain context every time | AI reads current state in 1 command |
| No priority ordering | AI picks highest priority task automatically |
| Bugs found during coding get lost | AI creates bug tickets immediately |
| Architecture decisions forgotten | ADRs stored, future sessions read them |
| No coordination between agents | Shared database = shared state |
| "What did I even do last week?" | `notion-cli stats` shows full breakdown |

## What to Store in Notion

Based on [real workflows from the vibe coding community](https://vibecoder.me/tools/notion):

| What | Why the AI needs it | Notion Feature |
|------|---|---|
| **Tasks & priorities** | AI picks what to work on next | Database: Status + Priority + Estimate |
| **PRD / specs** | AI builds the right thing first time | Pages ([best practice #1](https://www.softr.io/blog/vibe-coding-best-practices)) |
| **Bug reports** | AI checks known issues before debugging | Database with repro steps |
| **Architecture decisions (ADR)** | AI doesn't re-invent past decisions | Pages in ADR format |
| **Sprint goals & deadlines** | AI aligns work with timeline | Database with due dates |
| **Prompts & decisions log** | Future sessions understand evolution ([best practice #6](https://www.softr.io/blog/vibe-coding-best-practices)) | Pages / comments |
| **API contracts** | AI generates correct code first time | Pages with specs |
| **Design specs & assets** | AI matches UI to design system | Database with hex codes, typography |

> Real example: one developer used Claude + Notion to extract "6 user stories, 12 functional requirements, 6 UX steps, 5 edge cases, 10 milestones" into **39 tasks in 10 minutes** — work that previously took hours ([source](https://www.improving.com/thoughts/claude-and-notion-product-workflow-automation/)).

## Quick Start (5 minutes)

### 1. Create a Tasks Database in Notion

| Property | Type | Values |
|----------|------|--------|
| Task | Title | — |
| Status | Status | Not started, In progress, Done |
| Priority | Select | Urgent, High, Medium, Low |
| Type | Select | Feature, Bug, Refactor, Research, DevOps |
| Estimate | Select | XS, S, M, L, XL |

### 2. Get a Notion Integration Token

1. https://www.notion.so/profile/integrations → New integration
2. Enable ALL capabilities (Read + Update + Insert content + comments)
3. Share your pages with the integration (... → Add connections)

### 3. Install notion-cli

```bash
curl -L https://github.com/varanakonda/notion-cli/releases/latest/download/notion-cli-linux-amd64 -o notion-cli
chmod +x notion-cli && sudo mv notion-cli /usr/local/bin/
echo 'NOTION_INTERNAL_INTEGRATION_SECRET=ntn_YOUR_TOKEN' >> .env
notion-cli me  # verify
```

### 4. Tell Your AI Agent About Notion

Add to `CLAUDE.md` / `.cursorrules` / `AGENTS.md`:

```markdown
## Task Management — Notion

Tasks database: <your-database-id>

### Every Session Start
notion-cli find <db-id> "status:In progress"
notion-cli find <db-id> "status:Not started priority:Urgent" -l 5

### When Starting Work
notion-cli page update <id> '{"Status":{"status":{"name":"In progress"}}}'

### When Done
notion-cli page update <id> '{"Status":{"status":{"name":"Done"}}}'
notion-cli comment add <id> "Done: <what was implemented, what tests pass>"

### When You Find a Bug
notion-cli db add <db-id> '{"Task":{"title":[{"text":{"content":"Bug: <description>"}}]},"Type":{"select":{"name":"Bug"}},"Priority":{"select":{"name":"High"}}}'

### When Blocked
notion-cli find <db-id> "status:Not started" -l 5
Pick something unblocked.
```

## Workflows

### Morning Standup (AI runs automatically)

```bash
notion-cli stats <db-id> -g Status        # "12 done, 5 in progress, 28 not started"
notion-cli find <db-id> "status:In progress"  # what's active
notion-cli find <db-id> "priority:Urgent status:Not started" -l 3  # what's next
```

AI reports: "3 tasks in progress, 2 urgent tasks waiting. Recommend finishing the auth refactor first."

### AI Auto-Picks Tasks

In your agent config:
> "If no task specified, pick highest priority Not Started task and start it."

```bash
notion-cli find <db-id> "status:Not started priority:Urgent" -l 1 --json
# → AI reads task, updates status, starts coding
```

### Bug Triage During Coding

AI finds a bug while working on something else:

```bash
# Create ticket immediately
notion-cli db add <db-id> '{"Task":{"title":[{"text":{"content":"Bug: NPE in auth when token expired"}}]},"Type":{"select":{"name":"Bug"}},"Priority":{"select":{"name":"High"}}}'

# Add context as comment
notion-cli comment add <page-id> "Found in auth/middleware.ts:42. JWT exp < now but refresh token valid. Needs try/catch."
```

Bug is tracked. AI continues working on the original task.

### PRD → 39 Tasks in 10 Minutes

Feed a PRD to your AI agent:
> "Read this PRD. Extract user stories, requirements, edge cases. Create tasks in Notion with priorities and estimates."

```bash
# AI creates each task
notion-cli db add <db-id> '{"Task":{"title":[{"text":{"content":"US-1: User can sign up with email"}}]},"Priority":{"select":{"name":"High"}},"Type":{"select":{"name":"Feature"}},"Estimate":{"select":{"name":"M"}}}'

# Repeat for all extracted tasks
```

### Architecture Decision Records

AI makes a design choice — log it so future sessions know WHY:

```bash
notion-cli page create <parent-id> "ADR: Zustand over Redux"
notion-cli page append <page-id> "## Context
Dashboard needs client state management.

## Decision
Zustand. Less boilerplate, better TS support, 1KB vs 7KB.

## Status
Accepted. Implemented in PR #42."
```

### Multi-Agent Coordination

Agent A (backend) and Agent B (frontend) share the same Notion database:

```bash
# Agent A finishes API:
notion-cli page update <task-id> '{"Status":{"status":{"name":"Done"}}}'
notion-cli comment add <task-id> "API ready: POST /api/users → {id, name, email}. Auth required."

# Agent B reads before implementing frontend:
notion-cli comment list <task-id>
# → sees API contract, implements correctly first time
```

### Weekly Export / Backup

```bash
notion-cli export db <db-id> -o ./docs/notion-backup/
git add docs/notion-backup/ && git commit -m "backup: notion snapshot"
```

Now AI can read task data even without API access (offline, rate limited, or in CI).

## Why Not Just MCP?

| | notion-cli | Notion MCP |
|---|---|---|
| Speed | ~600ms cold start | 2-5s per call |
| Stability | Binary, no connection state | Drops randomly, needs reconnect |
| Setup | Download binary, set env var | Configure MCP server, JSON config |
| CI/CD | Works in any shell | Needs MCP runtime |
| Batch ops | `batch --file ops.json` | One call at a time |
| Offline | `export` → local files | Requires connection |

## Why Not Just .md Files in Git?

Fair question. Obsidian + markdown files also persist between sessions. Here's when each wins:

**Use Notion when you need to QUERY data:**
- "Show me all urgent unfinished tasks" → `notion-cli find <db> "priority:Urgent status:Not started"`
- "How many tasks done this week?" → `notion-cli stats <db> -g Status`
- "Update 50 tasks at once" → `notion-cli bulk update <db> -w Status=Backlog -s ...`

With .md files, this means grepping frontmatter across hundreds of files. Slow, fragile, no relations.

**Use Notion for structured, queryable, relational data:**
- Tasks with status/priority/assignee/sprint/due date
- Bugs linked to projects linked to milestones
- Multiple views of same data: Kanban board + Timeline + Calendar + Table
- Computed fields: formulas, rollups, auto-timestamps
- Comments on individual records (AI leaves notes, you read in Notion UI)

**Keep in .md files (git) — docs that live with code:**
- Architecture decisions (ADR) — referenced from code
- README, CONTRIBUTING, CLAUDE.md, AGENTS.md
- API specs, design docs — versioned with the code
- Large text AI reads in full — cheaper to `cat file.md` than API call

**The real difference:** .md files are documents. Notion databases are **queryable structured data with relations and views**. You don't pick one — you use both:

```
Notion = task/bug/sprint tracker (structured, queryable, visual)
Git .md = docs, specs, decisions (versioned, code-adjacent, offline)
notion-cli export = bridge (Notion → .md when you need offline access)
```

## Why Not Just AI Memory?

AI memory (context window, CLAUDE.md) is great for **current session state**. But it can't:
- Survive between sessions (context resets)
- Be shared between multiple agents
- Be queried ("show me all bugs from last week")
- Show you a Kanban board
- Track due dates and send reminders
- Hold 300 tasks without eating your context window

## Tips

1. **Start small** — Tasks DB with Status + Priority. Add properties as patterns emerge.
2. **Let the AI manage itself** — tell it to create subtasks, log bugs, update status.
3. **Review in Notion UI** — AI writes via CLI, you review in Notion's board view.
4. **PRD first** — write a short spec before coding ([best practice #1](https://www.softr.io/blog/vibe-coding-best-practices)). AI extracts tasks from it.
5. **Log decisions** — every "why did we choose X" gets a page. Future AI sessions will thank you.
6. **Export weekly** — git-friendly backup, works offline.
7. **Comments as communication** — between you and AI, between agents, between sessions.

## Real-World Examples

### Notion's Own Design Team
Notion's designers [haven't written front-end code in 3 months](https://www.lennysnewsletter.com/p/i-havent-written-a-single-line-of) — they prototype with Claude Code in a 3-pane layout: terminal (Claude Code) + code editor (Cursor) + live browser preview. Notion stores the design specs, Claude builds the code.

### Bidirectional Sync: Draft in CLI, Collaborate in Notion
[Hannah Stulberg's workflow](https://hannahstulberg.substack.com/p/claude-code-for-everything-draft-in-claude-code-collaborate-in-notion): custom `/push-to-notion` and `/pull-from-notion` commands. Claude Code drafts locally → pushes to Notion for team review → pulls edits back. Key: Claude **compares diff** before overwriting — no lost work.

With notion-cli this becomes:
```bash
# Push your local doc to Notion
notion-cli page create <parent-id> "Feature Spec: Auth Flow"
notion-cli page append <page-id> "$(cat docs/auth-spec.md)"

# Team reviews and comments in Notion UI

# Pull comments back
notion-cli comment list <page-id>
```

### Notion as Pipeline State Machine
[Síntesi automated their content pipeline](https://www.sintesi.studio/blog/claude-cowork-dispatch-notion-content-workflow): Claude reads Notion DB → picks tasks in "Idea" status → generates draft → updates status to "Draft" → human reviews → publishes.

Same pattern works for code: task goes through Not started → In progress → Code review → Done. AI reads the current state and acts accordingly.

### Why People Build Alternatives to MCP
Developers build [cloud-hosted MCP servers](https://forum.cursor.com/t/free-notion-mcp-server-for-cursor-cloud-hosted-via-apify-sse-supported/146339) because local MCP is "flaky." notion-cli avoids this entirely — it's a stateless binary, no persistent connection, no server to maintain.

## Further Reading

- [Notion MCP Setup Guide](https://developers.notion.com/docs/mcp)
- [Claude + Notion Product Workflow](https://www.improving.com/thoughts/claude-and-notion-product-workflow-automation/)
- [8 Vibe Coding Best Practices](https://www.softr.io/blog/vibe-coding-best-practices)
- [Notion for Vibe Coders](https://vibecoder.me/tools/notion)
- [Notion 3.0: Custom Agents](https://www.notion.com/releases/2026-02-24)
