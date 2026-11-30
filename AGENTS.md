# Snooker Agent Rules

## Scope

This repository is a Snooker UE5.8.4 project with three UE-independent C++17 libraries:
`PhysicsCore`, `RulesCore`, and `AICore`.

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
- Current UE project/plugin files are a skeleton; do not claim UE acceptance without an actual editor/build test.
- README placeholders under `UnrealProject/Content` are not `.uasset` or `.umap` resources.
- Do not fabricate `EngineAssociation` before the installed engine is verified.

## Low-context workflow

- At session start, read `docs/PROJECT_STATE.md` and the current task entry only.
- Use `docs/UE5_NEW_MACHINE_HANDOFF.md` as an index; do not read it fully unless doing machine handoff work.
- One session handles one clear, verifiable vertical slice. It may read direct upstream/downstream task contracts, but must not expand the implementation scope.
- Default context budget: at most 5 code files, 3 test files, and 2 task/design documents before narrowing or asking for more context.
- Locate symbols with `rg -n` before opening files.
- Do not scan the whole repository, `data/baselines/*.csv`, `docs/evidence`, `build`, or `build-evidence` by default.
- Store dynamic state in `docs/PROJECT_STATE.md`; store durable decisions in `docs/DECISIONS.md`; store session handoffs in `docs/sessions/`.

## Verification and status

- Run both Debug and Release validation for code changes unless the task explicitly narrows verification.
- Do not skip tests, loosen tolerances, or change expected baselines just to pass.
- A task with an unverified UE/target-hardware acceptance remains `REVIEW`, not `DONE`.
- Update `docs/TASK_STATUS.md` with implementation, tests, evidence, and remaining acceptance.
- After a meaningful session, create or update a checkpoint under `docs/sessions/`.

## Git and generated files

- Use the repository's existing local identity; do not change global Git config.
- Do not force-push.
- Do not commit `build/`, `build-evidence/`, `.vs/`, `Intermediate/`, `Binaries/`, `Saved/`, `DerivedDataCache/`, `.sln`, or local user settings.
- Before commit: inspect `git status`, run `git diff --check`, and review the staged file list.
- Keep task commits focused and use a task/document-oriented subject.

## Failure handling

- Find the root cause; do not hide failures with mocks or broad acceptance changes.
- Retry the same task at most three times after the first failure.
- After the fourth repeated blocking failure, stop dependent work, mark the task `BLOCKED`, and report the exact cause and required external change.
