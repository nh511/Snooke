# Snooker Agent Rules

## Scope

This repository is a Snooker UE5.8.4 project with three UE-independent C++17 libraries:
`PhysicsCore`, `RulesCore`, and `AICore`.

## Project Harness

- Explicitly apply `$project-harness` for every Snooker task from preflight through verification and handoff. Read its installed `project-harness/SKILL.md` under `$CODEX_HOME/skills` (default `~/.codex/skills`) at the start of each session.
- Install `project-harness/` from [nh511/My-general-skills](https://github.com/nh511/My-general-skills/tree/00483b32c3117411a0582854ecfca2abe069e004/project-harness) on a machine where the skill is missing. The skill disables implicit invocation.
- Choose Lite, Standard or Full for the task's scope. Treat Snooke as a software project with an Unreal Engine target. Use its existing state, task, evidence and handoff files and the acceptance rules below.

## Architecture invariants

- `PhysicsCore`, `RulesCore`, and `AICore` must not include Unreal headers.
- Do not copy core `.cpp`/`.h` files into `UnrealProject` or a plugin.
- UE Plugin integration must compile the same repository source files.
- UE must submit `ShotInput` through `ISnookerPhysicsService`; it must not directly edit ball state, scores, or rules state.
- PhysicsCore owns the result of the snooker ball simulation. Do not use Chaos to decide ball-table outcomes.
- RulesCore owns scoring, fouls, turns, Free Ball, Miss, color phases, frame end, and rule-state transitions.
- `PhysicsFault` is a separate fault channel; do not invent a `Fault` physics event without updating the protocol and tests.

## UE constraints

- Target Unreal Engine version is exactly 5.8.4.
- Do not claim UE acceptance without an actual editor/build test; check the current implementation rather than assuming the skeleton status is permanent.
- README placeholders under `UnrealProject/Content` are not `.uasset` or `.umap` resources.
- Do not fabricate `EngineAssociation` before the installed engine is verified.

## Low-context workflow

- At session start, check `git status --short --branch` and `git log -1 --oneline`, then read `docs/PROJECT_STATE.md` and its active checkpoint, if any.
- Code and Git describe the current implementation; `docs/EXECUTABLE_TASKS.md` defines acceptance; the main table in `docs/TASK_STATUS.md` owns task status. State cards/checkpoints are dated navigation, not proof of current behavior. Revalidate only facts consequential to the current task.
- Read Markdown with UTF-8, for example `Get-Content -LiteralPath <file> -Encoding UTF8`; never write console mojibake back to a file.
- Use `docs/UE5_NEW_MACHINE_HANDOFF.md` as an index; do not read it fully unless doing machine handoff work.
- One session handles one clear, verifiable vertical slice. It may read direct upstream/downstream task contracts, but must not expand the implementation scope.
- Start with about 3-5 relevant code/test files and task/design excerpts. This is a reading heuristic, not a hard correctness limit: follow a concrete dependency when needed and briefly state why the scope expands. Do not ask the user merely to read a necessary dependency.
- Locate symbols with `rg -n` before opening files. Read bounded excerpts and summarize results; save full logs to files and show only the first relevant error and nearby lines.
- Do not repeat a completed test run unless relevant code, configuration, or environment changed, or the current task specifically requires fresh verification.
- Do not scan the whole repository, `data/baselines/*.csv`, `docs/evidence`, `build`, or `build-evidence` by default.
- Store dynamic state in `docs/PROJECT_STATE.md`; store durable decisions in `docs/DECISIONS.md`; store session handoffs in `docs/sessions/`.

## Verification and status

- Run both Debug and Release validation for code changes unless the task explicitly narrows verification.
- Do not skip tests, loosen tolerances, or change expected baselines just to pass.
- A task with an unverified UE/target-hardware acceptance remains `REVIEW`, not `DONE`.
- Update `docs/TASK_STATUS.md` with implementation, tests, evidence, and remaining acceptance.
- Documentation-only changes need UTF-8, reference, format and state-consistency checks, not a rebuild of all C++ targets.
- At completion, interruption or a session boundary, create/update a short checkpoint under `docs/sessions/` for unfinished or multi-session work; update the active pointer in `docs/PROJECT_STATE.md`. For a trivial finished documentation change, a focused commit and state update are sufficient.
- End every project task's final response with a copyable next-session prompt in a fenced text block, including when the task is DONE, awaiting review, or blocked. Specify `$project-harness`, the state/checkpoint to read, live Git verification, and the next task or action and its scope. Put the same prompt in the checkpoint when one is used. If the next task is undecided, ask the next session to verify the state and confirm scope before implementation.

## Git and generated files

- Use the repository's existing local identity; do not change global Git config.
- Do not force-push.
- Do not commit `build/`, `build-evidence/`, `.vs/`, `Intermediate/`, `Binaries/`, `Saved/`, `DerivedDataCache/`, `.sln`, or local user settings.
- Before commit: inspect `git status`, run `git diff --check`, and review the staged file list.
- Keep task commits focused and use a task/document-oriented subject. Commit/push only within the user-authorized scope; a checkpoint is not authorization for unrelated mutations.
- After each authorized task passes acceptance, fetch and integrate upstream commits and required Git LFS objects, then push its changes and verify the live GitHub ref.
- Never store an ever-stale `latest commit`, `working tree clean` or `remote synced` as a timeless fact. Label baseline commits and query Git for live state; cached `origin/main` alone is not a fresh remote verification.

## Failure handling

- Find the root cause; do not hide failures with mocks or broad acceptance changes.
- Track failures per task/checkpoint: after the initial failed attempt, allow at most three repair retries. Preserve root causes and attempt counts across sessions.
- After the fourth repeated blocking failure, stop dependent work, mark the task `BLOCKED`, and report the exact cause and required external change.
