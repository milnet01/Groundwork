# Groundwork — instructions for Claude Code

## Where this project is

**State:** 4 — Between items.
**In flight:** 0.6.2. The 2026-12-22 review (GRND-0124–0230) was fixed in nine batches and tagged `review-2026-12-22` (pushed, CI green); GRND-0157 and GRND-0119 built 2026-12-24 and the CHANGELOG filled. The new-wording parts (GRND-0213 V-055, 0215 V-084, 0219 V-071, V-074) built 2026-12-24, so GRND-0213 is done. Still open in 0.6.2: the other parts of GRND-0215, 0219–0221, 0223–0228 and 0230. Releasing 0.6.2 waits for the user: GRND-0157 untried with a real refused password, GRND-0119's trigger only dry-run. 0.6.1 released 2026-11-06 (GitHub and OBS), GRND-0066's Windows step and GRND-0111 in a VM still untried; the v0.5.0 tag exists but was never published (its GitHub check failed). Unreleased: GRND-0118, 0119, 0121, 0122, 0157, the review fixes; GRND-0120, 0123 open from the 2026-11-07 reinstall. GRND-0096 waits for an Ants Terminal 0.8.0 tag. Translations are machine-checked by Gemini, DeepSeek and Qwen (DeepSeek's last ko, zh_CN, zu and xh parts owed) and all stay drafts; GRND-0033 waits for a fluent Afrikaans reader.

> Keep the two lines above true, and keep them to two lines. They are
> the only position this project records. Everything else about where
> work stands is read off things that cannot lie — whether a spec exists,
> whether tests fail, what `git status` says, whether the roadmap bullet
> is 🚧. Reasoning: [`docs/history/claude-md.md`](docs/history/claude-md.md).
>
> **There is deliberately no `Next:` line.** The next action follows from
> the state — `~/.claude/workflow.md` names what each state leads to —
> and once the roadmap has items, from the roadmap.

## How work is done here

- **`~/.claude/workflow.md`** — the states, the gates, and what "done"
  means. Read in place. This project does not have its own copy.
- **`~/.claude/standards/`** — how to write code, tests, commits,
  documents, releases. Also read in place.

Neither is summarised here. Nor are `~/.claude/CLAUDE.md`'s working
principles, token rules and writing rules, which bind here as they stand.

## Ants MCP

`~/.claude/CLAUDE.md` rule 18 governs the verbs. Findings about Ants MCP
itself go in
`/mnt/Games/Scripts/Linux/Ants_MCP_Feedback_Files/Groundwork_Ants_MCP_Feedback.md`,
through `feedback_log op:"append_finding"`.

## This project's own facts

Everything below is specific to this project, which is why it lives here
rather than in a standard.

### Stack

C++20 and Qt 6, built with CMake and Ninja, tested with Qt Test under
CTest (`docs/design.md`, ADR-0001).

### Build and test

The CI gate is `scripts/local-ci.sh`. GitHub's `ci.yml` calls it and adds
no steps of its own, so a change to CI goes in the script. It has two modes:

- `./scripts/local-ci.sh` — the full gate: builds into `build/` and runs
  `ctest`. `GROUNDWORK_JOBS` sets parallel compiles and tests (default 4).
- `./scripts/local-ci.sh --docs` — every check that needs no build.

Every push runs the gate. `.githooks/pre-push` hands off to
`~/.claude/githooks/pre-push`, which picks `--docs` when every changed
path matches the script's `--docs-glob`. A fresh clone needs this once:

```bash
git config core.hooksPath .githooks
git config ants.gate.command  ./scripts/local-ci.sh
git config ants.gate.docsMode --docs
git config ants.gate.docsGlob "$(./scripts/local-ci.sh --docs-glob)"
```

Linter versions are pinned in `scripts/ci-tools.env`. The workflow
installs those versions, and the gate warns locally when yours differ.

Qt is pinned only through the runner image (`ubuntu-24.04` in
`ci.yml`). Its Qt 6 is older than Tumbleweed's, so a Qt API newer than the runner's passes the local gate
and fails on GitHub: `QTimeZone::UTC` (Qt 6.5) left CI red for twelve
pushes on 2026-10-29 and cost the v0.5.0 tag, which was never
published. After a push, read `gh run list --commit <full SHA>`.

### Translations

Before changing any text a user sees, or a `translations/*.ts` file,
read `docs/reference/translations.md`: refreshing the files, the
`lupdate` context trap, right-to-left marks, and when a language leaves
draft.

### Item checks never run as root

The wizard and the Worker both run as the user; only a step with
`needsRoot` goes through `sudo` (docs/design.md, Root). So the
Worker's re-check before an apply cannot read a root-only file either.
A check that needs root reads "couldn't tell" everywhere, and the
Worker skips the item forever. Read only what the user can read, and
treat an unreadable setting as "not done" where applying fixes it
(GRND-0057's fix, 070964c).

### Roadmap IDs

`GRND-NNNN`, per `roadmap-format.md` § 3.5.1. Commit subjects
are `<ID>: <description>`, per `commits.md`.

The roadmap lives in the Ants roadmap store (project slug `groundwork`).
`ROADMAP.md` is generated from it, so hand edits are discarded by the next
write. Read it with `roadmap_query` and change it with `roadmap_log`.

The roadmap is split by version: one
`## X.Y.Z — <theme>` section per release, in order, then
`## Backlog — no version yet` last. Create a version section with
`roadmap_log op:create_section` when design places items in it.

The prefix is pinned in `.ants/project.json` (`id_format.prefix`), set with
`project_settings op:"set"`. Without it, the first id would be derived from
the directory name as `GROU-0001`.

### Reviews and specs

The user ruled on 2026-10-07: this project runs no reviews. The
`review-contract` gate (`~/.claude/CLAUDE.md` rule 14) is cancelled for
every document here, and no review skill runs as a gate on code or
documents. Write a spec only where `spec-format.md` § 1 says one is
needed; otherwise write none.

### Overrides

Any place this project deliberately departs from a global standard goes
in `docs/standards/`, with the reason. If that directory is empty, there
are none.
