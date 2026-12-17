# Task Status

Authority: DEVELOPMENT_PLAN.md and EXECUTABLE_TASKS.md (UE 5.8.4 + standalone C++17).
Unlisted tasks are TODO. A partial implementation is not DONE.

| ID | Status | Evidence / Remaining acceptance |
|---|---|---|
| FND-001 | DONE | Git initialized; independent source-copy Debug/Release configure, build and CTest passed (exit 0) |
| FND-002 | DONE | UE5.8.4 CL58902052 official association, project generation, Editor Win64 Development/DebugGame builds all exit 0; final independent Debug/Release 94/94. Real GUI and four Snooker DLLs + EnhancedInput verified; en-culture engine startup smoke 429/429, zh engine-localization self-test boundary documented. See evidence/fnd002-20261130.md. Shared physical core compilation is tracked in COR-009. |
| FND-003 | DONE | Eight-folder naming manifest/docs; actual UE5.8.4 Material, own-OBJ StaticMesh and World saved/reloaded, 50 cm dimensions and map references verified in commandlet and real GUI. Resource-layout CTest 1/1; core Debug/Release 94/94, all exit 0. See evidence/fnd003-20261130.md. Gameplay assets remain later tasks. |
| FND-004 | DONE | Independent clean clone restored three LFS packages with matching SHA-256/size and eight project/plugin configuration files. UE5.8.4 project generation, Development build and real Editor/DLL/resource load all passed. Fresh core Debug/Release 94/94 each after the portable bundle output fix. GitHub HTTPS clone of 2077390 downloaded and verified all three LFS objects. See [acceptance](evidence/fnd004-20261130.md) and [checkpoint](sessions/2026-11-30-fnd-004-checkpoint.md). |
| FND-005 | DONE | SI/basis conversion specification and standalone tests passed; real UE wrappers deferred to COR-008 |
| FND-006 | DONE | Existing header-only logger forwarded to six native UE categories with ShotId/UTF-8, core/native filtering and enforced production Warning floor. Actual UE5.8.4 Development + Shipping builds exit 0; seven real Editor diagnostic cases pass (18/24/18/6/12/0/12 records), all exits 0. Core Debug/Release 94/94 each. See [evidence](evidence/fnd006-20261130.md) and [checkpoint](sessions/2026-11-30-fnd-006-checkpoint.md). Gameplay service integration remains COR-007..010. |
| FND-007 | DONE | Fresh-source core Debug/Release CTest 94/94 each (exit 0); intentional numeric failure returns raw 1 and non-inverted CTest 8 in both configurations. Actual UE5.8.4 Editor build and two real Automation tests (ModuleLoading/BasicUnits) pass, Editor/driver exits 0, cold DDC. See [evidence](evidence/fnd007-20261130.md), [entry points](UE_AUTOMATION.md) and [checkpoint](sessions/2026-11-30-fnd-007-checkpoint.md). |
| FND-008 | DONE | Shared DebugOptions covers five flags, all/none, ini, startup and runtime switching. Fresh core Debug/Release each 95/95. UE5.8.4 Development, DebugGame and Shipping builds pass. Actual Editor Automation 7/7 in both configurations. D3D12 captures prove the centimeter collision marker, unlit step label, other categories and all/none. Shipping guards pass. Launcher lists Snooker and rebuilt working-project Editor displays the real 1509-step export. See [evidence](evidence/fnd008-20261130.md) and [checkpoint](sessions/2026-11-30-fnd-008-checkpoint.md). |
| COR-001 | DONE | Public math headers in PhysicsCore/include/Snooker/Math; Debug/Release CTest 5/5 |
| COR-002 | DONE | Four standalone targets build separately; clean-copy Debug/Release CTest 7/7 |
| COR-003 | DONE | snooker_validation loads parameters and snapshot; empty-state/math tests passed in Debug/Release |
| COR-004 | DONE | Seven parameter categories, schema/defaults and versions verified. PhysicsBundle v2 is read from the same parameters.bundle by CLI and the real UE World Subsystem path. COR-010 UE5.8.4 Development/DebugGame Automation 13/13 each and core Debug/Release 96/96 provide acceptance. Existing input-file/CLI/UE full parameter text rechecked for all eight configuration/scene pairs. Original acceptance fully covered. See [closure](sessions/2026-12-01-cor-004-checkpoint.md) and [COR-010 evidence](evidence/cor010-20261201.md). |
| DAT-001 | DONE | UE5.8.4 CL58902052 Development and DebugGame each built and passed 2/2 Editor Automation tests. Both saved, unloaded, reloaded and imported all eight ball types, rejected an unversioned package and nine invalid inputs, and verified visual-material isolation. Standalone C++17 Debug and Release each passed 96/96, including persistence, parsing and bundle byte parity. See [evidence](evidence/dat001-20261201.md) and [checkpoint](sessions/2026-12-01-dat-001-checkpoint.md). |
| PHY-001 | DONE | Public BallState copy independence, equality, contact validation and serialization passed |
| PHY-002 | DONE | Default 240 Hz clock; identical state at 30/60/120 FPS; debt, restore and invalid time tested |
| PHY-003 | DONE | Snapshot v2 restores clock remainder and ball state; persisted continuation matches uninterrupted execution |
| COR-005 | DONE | ShotRecord schema/sample and file round trip passed with embedded config/input/snapshots/events/result; not physical replay |
| DAT-003 | DONE | UClothProfileAsset imports nine editable fields through core ClothProfile validation. Standalone Debug and Release each passed 96/96, including different sliding speeds on dry and damp cloth. UE5.8.4 Development and DebugGame each built and passed 2/2 Editor tests covering two disk round trips and seven invalid inputs. See [evidence](evidence/dat003-20261208.md) and [checkpoint](sessions/2026-12-09-dat-003-checkpoint.md). |
| PHY-004 | DONE | Contact sliding friction and combined slide-to-stop tests passed; no energy gain |
| PHY-005 | DONE | Rolling distance decreases with resistance; analytic stop distance and combined stable stop passed |
| PHY-006 | DONE | Sliding torque integration, follow/backspin and symmetric side-spin decay passed |
| PHY-007 | DONE | High-speed remains sliding; contact-friction transition and low-slip hysteresis passed |
| PHY-008 | DONE | Sustained sleep/wake/timer guards and settled state at 30/60/120 FPS passed |
| COR-006 | DONE | Multi-ball viewer/geometry/event jump/playback passed Chrome desktop/mobile plus Debug/Release parser regression 67/67 |
| COR-007 | DONE | World Subsystem and ball/table component skeletons, original native core protocol, private event/fault subscription channels, explicit unavailable operations. Actual UE5.8.4 Development/DebugGame builds and lifecycle Automation 3/3 each passed; fresh C++17 core Debug/Release 95/95 each, all exits 0. Failures 0, repair retries 0/3. See [evidence](evidence/cor007-20261201.md) and [checkpoint](sessions/2026-12-01-cor-007-checkpoint.md). Conversion/backend/source/parity acceptance is tracked in COR-008..010. |
| COR-008 | DONE | Checked Vec3d/FVector, Quatd/FQuat and Transformd/FTransform adapter conversions; units, handedness, polar/axial rules and transactional errors. Actual UE5.8.4 Development/DebugGame builds exit 0; Automation 4/4 each, Editor/driver all 0. Fresh Debug all 95 cases covered (94 initial passes plus failed-only 1/1 after sandbox EPERM repair); fresh Release 95/95, build/CTest/repair driver all 0. Initial Debug CTest 8/driver 1 retained; acceptance failures 1, successful repair retries 1/3, no tolerance/baseline changes. See [evidence](evidence/cor008-20261201.md) and [checkpoint](sessions/2026-12-01-cor-008-checkpoint.md). COR-009/010 were not started at COR-008 acceptance; current source integration is tracked in COR-009. |
| COR-009 | DONE | Original repository PhysicsCore (33) + RulesCore (18) TUs compiled directly by UBT, no source copies/prebuilt core archives. Actual UE5.8.4 Development/DebugGame build=0; each real Automation suite 8/8 (COR-007/008/009), Editor/driver=0. Final-source C++17 Debug/Release CTest 95/95 each, all exits 0. Both configs 51/51 original compile/link inputs, CRT/STL and parser DLL export/import verified; no UE core includes, no state/protocol edits, user mesh preserved/excluded. Initial export-macro compile failure build=6/driver=1; repair retry 1/3 succeeded. See [evidence](evidence/cor009-20261201.md) and [checkpoint](sessions/2026-12-01-cor-009-checkpoint.md). Backend/parity acceptance is tracked separately in COR-010. |
| COR-010 | DONE | Real world Subsystem owns/forwards the original service; four-scene CLI/UE ordered-event, complete snapshot/pocket and independent PhysicsFault parity at tolerance 0. Fresh UE5.8.4 Development/DebugGame build/Automation/Editor/driver all0, each13/13; C++17 Debug/Release CTest96/96 each, all exits0. Real input perturbation reports step0/ball1/input.forwardSpeed/CLI0.3/UE0.25. Both configs51/51 original objects;118 core sources/headers have no UE includes; fresh395-input source and unchanged/excluded user mesh verified. Initial missing serializer DLL export build6/driver1 fixed in retry1/3; sandbox Node EPERM separately isolated, unchanged-binary retest passed. See [evidence](evidence/cor010-20261201.md) and [checkpoint](sessions/2026-12-01-cor-010-checkpoint.md). No other task started. |
| DAT-002 | DONE | Editable UTableDefinitionAsset imports snooker-table-v1 through the core parser. UE5.8.4 Development and DebugGame each passed 2/2 Editor tests, including real disk reload of two sizes and invalid-input rejection. Complete standard/training outputs matched the standalone CLI byte for byte (722/489 bytes) in both configurations. Core Debug/Release each passed 96/96. See [evidence](evidence/dat002-20261208.md) and [checkpoint](sessions/2026-12-08-dat-002-checkpoint.md). |
| DAT-004 | DONE | UCushionProfileAsset imports seven fields with the core validator. Debug and Release each passed 96/96, including mixed rail materials resolved by ID in reverse input order. UE5.8.4 Development and DebugGame each built and passed 2/2 Editor tests covering two disk reloads, matching table references and ten invalid inputs. Both serialized profiles matched across all four configurations. See [evidence](evidence/dat004-20261209.md) and [checkpoint](sessions/2026-12-09-dat-004-checkpoint.md). |
| DAT-005 | DONE | UPocketProfileAsset imports ten fields through the core validator. Debug and Release each passed 96/96, including independent capture depth tuning on a mixed-profile table. UE5.8.4 Development and DebugGame each built and passed 2/2 Editor tests covering two disk reloads, table references, ejection speed edits and 14 invalid inputs. Both presets matched across all four configurations. See [evidence](evidence/dat005-20261209.md) and [checkpoint](sessions/2026-12-09-dat-005-checkpoint.md). |
| DAT-006 | DONE | UCueProfileAsset imports ten fields through CueProfile. Debug and Release each passed 96/96. UE5.8.4 Development and DebugGame each built and passed 2/2 Editor tests, including two disk reloads and 14 rejected inputs. ShotInput checks distinguish pullback, speed and offset limits without writing rule state. Both presets matched across all four configurations. See [evidence](evidence/dat006-20261209.md) and [checkpoint](sessions/2026-12-09-dat-006-checkpoint.md). |
| PHY-009 | DONE | Same shot from memory/file/record produces identical impulse and settled trajectory |
| PHY-010 | DONE | Effective-mass impulse, center/offset rotation, cap, conservation and CLI parity passed |
| PHY-011 | DONE | Swept-AABB candidate detection passed high-speed contact oracle, stable order and duplicate checks |
| PHY-012 | DONE | Constant-velocity sphere first-contact query passed high-speed/tangent/overlap/analytic tests; service integration pending |
| PHY-013 | DONE | Normal/tangential contact response passed center/thin/slow/spin and conservation tests |
| PHY-014 | DONE | Actual sequential collisions persisted/reloaded with embedded material and exact pre/post response verification |
| PHY-015 | DONE | Touching relations/motion queried read-only; resting/separating contacts add no spurious events |
| DAT-007 | DONE | Finite profile-driven geometry, regenerated dimensions and normal tests passed; real SVG visualization inspected |
| PHY-016 | DONE | Finite contour contacts distinguish diagnostic boundary, face/top edge and transition; no CCD/service claim |
| PHY-017 | DONE | Profile-driven local cushion response, side-spin impulse and saved one/two-rail response reconstruction passed |
| DAT-008 | DONE | Deterministic 22-ball opening, training/custom placements and occupied color-spot errors passed |
| RUL-001 | DONE | Independent MatchState phases, flags, unsigned scores and file save/restore/print passed |
| RUL-003 | DONE | Deterministic opening rack, stationary snapshot, reset scores/flags and transactional restart passed |
| RUL-004 | DONE | Red, color-after-red, final-color cursor and finished Ball On queries passed; FreeBall explicitly unsupported |
| PHY-018 | DONE | Pocket geometry, six-pocket engineering bundle, snapshot v3/v2 migration, single-ball pocket descent/recovery service and deterministic mid-pocket restore passed; multi-ball/full-table scheduling remains PHY-021 |
| PHY-019 | DONE | Pocket state transitions, once-only pot event, potted no-eject and explicit recovery event passed |
| PHY-020 | DONE | Eight fault codes, checkpoint/diagnostic separation, per-step event budget, frozen failed step and independent speed/timeout/event-loop fault-file replay passed; Debug/Release 54/54 |
| PHY-021 | DONE | Unified service/CLI, closed six-pocket boundary, multi-contact scheduling, 22-ball opening/training pot and mid-shot continuation passed; clean-copy Debug/Release 56/56 |
| REP-001 | DONE | shot-v2 embeds bundle/input/initial/final/events; real 22-ball record file round trip and malformed/order/reference/version rejection passed Debug/Release 56/56 |
| VAL-001 | DONE | UE5.8.4 Map_PhysicsLab runs all four developer presets on the shared core service. Development and DebugGame each passed the real PIE map test, matching the CLI final snapshots and ordered events. The D3D12 player view shows the six-pocket table and both collision balls without a HUD. Standalone Debug and Release each passed 96/96. See [evidence](evidence/val001-20261210.md) and [checkpoint](sessions/2026-12-10-val-001-checkpoint.md). |
| VAL-002 | DONE | Map_PhysicsLab displays the same recorded snapshot, paths, linear and angular arrows and contacts in perspective, overhead and timeline views. UE5.8.4 Development and DebugGame each passed 2/2 PIE tests, including four CLI comparisons. D3D12 captures show the three views at step 360. Standalone Debug and Release each passed 96/96. See [evidence](evidence/val002-20261210.md) and [checkpoint](sessions/2026-12-10-val-002-checkpoint.md). |
| VAL-003 | DONE | Fixed-step multi-ball CSV and JSON snapshots/parameters/events/geometry independently parsed by Node; Debug/Release 56/56 |
| VAL-004 | DONE | Center-strike 476-row short baseline, explicit speed perturbation and first differing step/ball/field report passed Debug/Release 57/57 |
| VAL-009 | DONE | Exact/tolerant trajectory, event and final-state comparison with first-field reports; contract tests and cross-config 22-ball/center outputs passed; Debug/Release 58/58 |
| REP-002 | DONE | Recomputed center/22-ball shot-v2 through shared service; exact events/final comparison and tampering rejection passed Debug/Release 59/59 |
| VAL-005 | DONE | Follow/draw collision, moving slide-to-roll transition, stop/spin traces and exact replay passed Debug/Release 61/61 |
| VAL-006 | DONE | Left/right cue offsets produce mirrored nonzero cushion deflection and axial spin; baselines/replay passed Debug/Release 62/62 |
| VAL-007 | DONE | One/two-rail, touching-rail and spin traces plus 30/60/120/144 FPS exact event/final/replay parity passed Debug/Release 66/66 |
| VAL-008 | DONE | Entry/jaw/mouth-stop/recovery/capture fixtures assert pot/no-pot and exact midpoint restore; Debug/Release 67/67 |
| VAL-010 | DONE | Measurement Markdown/CSV templates require identity, environment, units, uncertainty, source files and PhysicsBundle version linkage |
| REP-003 | DONE | Sparse solver checkpoints, exact step/time/event seek, first collision/pot and fault checkpoint tests passed Debug/Release 68/68 |
| RUL-002 | DONE | Read-only typed shot physics input validates metadata/events/pot transitions and cached result; real pot and corruption tests passed Debug/Release 69/69 |
| RUL-005 | DONE | Match-v2 nomination fields, normal red/color scoring, real physical pot integration, overflow and v1 migration passed Debug/Release 70/70 |
| RUL-006 | DONE | Cue-ball pot foul, ball-in-hand D placement, same-shot object-score suppression and invalid position/overlap rejection passed Debug/Release 71/71 |
| RUL-007 | DONE | Explicit legal/wrong/no-contact first-contact judgement by Ball On and ball metadata passed Debug/Release 72/72 |
| RUL-008 | DONE | Foul reasons and max(4,relevant value) opponent award including no-contact/cue-pot/illegal-pot/free-ball rejection passed Debug/Release 73/73 |
| RUL-009 | DONE | Same-shot multi-red/color/cue-pot legal and foul classification with event order passed Debug/Release 74/74 |
| RUL-010 | DONE | Continue-break, legal miss, foul and cue-in-hand turn switching passed Debug/Release 75/75 |
| RUL-011 | DONE | Own/highest-alternate/no-spot color respot and deterministic high-value multi-color ordering passed Debug/Release 76/76 |
| RUL-012 | DONE | Yellow-through-black ordered removal, no-respot, wrong-sequence/miss result and final black completion passed Debug/Release 77/77 |
| REP-004 | DONE | frame-v1 embeds game/bundle/match/physics/definitions/shot history; two-process continuation equals uninterrupted two shots; Debug/Release 78/78 |
| RUL-015 | DONE | Unequal-score winner, tied respotted black, black decision and deterministic next-frame opening passed Debug/Release 79/79 |
| RUL-013 | DONE | Ball-only two-edge snookered query, offer/nomination, Ball On value/respot and free-ball snooker restriction passed Debug/Release 80/80 |
| RUL-014 | DONE | Match/practice Miss policy, both-edge clear path, snookers-needed suppression and current/restore choices passed Debug/Release 81/81 |
| REP-005 | DONE | Explicit Match v1/Snapshot v2 migration, current frame/shot inspection and incompatible legacy/future reports passed Debug/Release 82/82 |
| REL-001 | REVIEW | Per-step/shot/search and collision-type timings plus counts export to CSV/summary; Unreal Insights and target hardware pending UE5 |
| REL-004 | DONE | Standalone fault package with checkpoint/bundle/input/log/manifest reproduces same fault from package only; Debug/Release 83/83 |
| REL-002 | DONE | 50-shot dual-config and 2000-shot Release deterministic stability passed; 0 faults, <1 MiB growth, no hang/unhandled exception |
| REL-006 | DONE | Server-authoritative shot/input/hash/resync/rollback/version-rejection design and automated content contract passed Debug/Release 85/85 |
| AIC-001 | DONE | Immutable AI query for match/physics/definitions/cue/legal Ball On and stable state hash passed Debug/Release 86/86 |
| AIC-002 | DONE | Ghost-ball legal target/pocket candidate, cut/risk fields and player-identical ShotInput conversion passed Debug/Release 87/87 |
| AIC-003 | DONE | Candidate shared-service evaluation, shot-v2 record, scoring diagnostics, immutable query and exact replay passed Debug/Release 88/88 |
| AIC-004 | DONE | Enumerated legal target/pocket/speed candidates, physically evaluated and selected a real scoring shot; Debug/Release 89/89 |
| AIC-005 | DONE | Seeded difficulty error plus offense/safety/risk explainable weighting selects different real easy/hard shots; Debug/Release 90/90 |
| INT-001 | DONE | SnookerGame implements all nine player phases, cancellation, permissions and logged rejection. UE5.8.4 Development and DebugGame each built and passed 4/4 Editor tests with 99 distinct state/event pairs verified. Shared logging 7/7, standalone Debug and Release 96/96 each. See [evidence](evidence/int001-20261211.md) and [checkpoint](sessions/2026-12-11-int-001-checkpoint.md). |
| INT-002 | DONE | Enhanced Input loads IMC_Snooker with eight player actions and three mouse button actions. UE5.8.4 Development and DebugGame each passed 10/10 including eight independent keyboard/mouse PIE tests. Standalone Debug and Release each passed 96/96. See [evidence](evidence/int002-20261211.md) and [checkpoint](sessions/2026-12-11-int-002-checkpoint.md). |
| INT-003 | DONE | Free walking in Map_PhysicsLab uses a swept capsule, acceleration, braking and state permissions. UE5.8.4 Development and DebugGame each passed 4/4 including a full circuit, table and thin-wall blocking, and real-time PIE movement. Standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/int003-20261216.md) and [checkpoint](sessions/2026-12-16-int-003-checkpoint.md). |
| INT-004 | DONE | Hold C to lower the camera by 55 cm and halve walking speed. UE5.8.4 Development and DebugGame each passed 6/6 including capsule and camera clearance at the rail. Standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/int004-20261216.md) and [checkpoint](sessions/2026-12-16-int-004-checkpoint.md). |
| INT-005 | DONE | Walking camera locks onto the cue ball, object balls, pockets and straight cushions. Switching preserves the serialized physics snapshot. UE 5.8.4 Development and DebugGame each passed 8/8, standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/int005-20261216.md) and [checkpoint](sessions/2026-12-16-int-005-checkpoint.md). |
| INT-006 | DONE | Shot-line stance candidates face the shot and clear the table, balls and blocked routes. UE 5.8.4 Development and DebugGame each passed 10/10, standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/int006-20261216.md) and [checkpoint](sessions/2026-12-16-int-006-checkpoint.md). |
| INT-007 | DONE | Checks body, cue, arms and bridge hand on INT-006 candidates. Rejection returns a reason and no stance, preserving the pawn transform and physics snapshot. UE 5.8.4 Development and DebugGame each passed 12/12, standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/int007-20261216.md) and [checkpoint](sessions/2026-12-16-int-007-checkpoint.md). |
| INT-008 | DONE | Mouse and right-stick aim share ShotInput direction with the 3D cue. UE 5.8.4 Development and DebugGame each built and passed 6/6, standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/int008-20261216.md) and [checkpoint](sessions/2026-12-16-int-008-checkpoint.md). |
| INT-009 | DONE | Mouse and gamepad fine adjustments preserve the coarse centre. Configurable rates change angular response while the mesh follows ShotInput. UE 5.8.4 Development and DebugGame each built and passed 8/8, standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/int009-20261216.md) and [checkpoint](sessions/2026-12-16-int-009-checkpoint.md). |
| INT-010 | DONE | Clicking the cue ball disc updates ShotInput and moves the mesh tip to the selected surface point. UE 5.8.4 Development and DebugGame each built and passed 9/9, standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/int010-20261216.md) and [checkpoint](sessions/2026-12-16-int-010-checkpoint.md). |
| INT-011 | DONE | Invalid strike points block release before CommitShot. Training explains offset and tip limits. Legal edge strikes show a miscue warning. UE 5.8.4 Development and DebugGame each built and passed 11/11, standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/int011-20261216.md) and [checkpoint](sessions/2026-12-16-int-011-checkpoint.md). |
| INT-012 | DONE | The cue moves back and forth along its axis without a strike. Ball positions, velocities and caller match state are unchanged. UE 5.8.4 Development and DebugGame each built and passed 13/13, standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/int012-20261216.md) and [checkpoint](sessions/2026-12-16-int-012-checkpoint.md). |
| INT-013 | DONE | Mouse drag and the right trigger set pullback within the cue profile limit. The draft cannot enter CommitShot until both inputs are released. UE 5.8.4 Development and DebugGame each built and passed 15/15, standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/int013-20261216.md) and [checkpoint](sessions/2026-12-16-int-013-checkpoint.md). |
| INT-014 | DONE | Mouse and trigger sampling record release time and smoothness-adjusted forward speed. At equal pullback, 1 and 2 m/s produced 0.165888 and 0.331776 N·s in PhysicsCore. UE 5.8.4 Development and DebugGame each built and passed 17/17, standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/int014-20261216.md) and [checkpoint](sessions/2026-12-16-int-014-checkpoint.md). |
| INT-015 | DONE | TryCommitShot captures input, table and match in CommitShot. Mouse and trigger each produced one CueStrike through the world service. Reentry, repeats and edits were blocked. UE 5.8.4 Development and DebugGame each passed 20/20. Standalone Debug 95/96 plus 1/1 on timeout retry, Release 96/96. No remaining acceptance. See [evidence](evidence/int015-20261216.md) and [checkpoint](sessions/2026-12-16-int-015-checkpoint.md). |
| INT-016 | DONE | A settled world shot publishes one RulesCore result before dismissal to FreeWalk. PIE verified the running lock, rejected input, fault, invalid metadata retry and service replacement. UE 5.8.4 Development and DebugGame each passed 25/25. Standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/int016-20261217.md) and [checkpoint](sessions/2026-12-17-int-016-checkpoint.md). |
| PRE-001 | DONE | The walking camera switches between eye and pulled-back views, preserves target locks and retracts at walls and the table. UE 5.8.4 Development and DebugGame each passed 11/11. D3D12 captures confirmed the view change. Standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/pre001-20261217.md) and [checkpoint](sessions/2026-12-17-pre-001-checkpoint.md). |
| PRE-002 | DONE | The approach camera moves behind the cue ball while keeping both balls visible. Cancel returns to the object lock. UE 5.8.4 Development and DebugGame each passed 16/16. Four D3D12 captures confirmed framing. Standalone Debug and Release each passed 96/96. No remaining acceptance. See [evidence](evidence/pre002-20261217.md) and [checkpoint](sessions/2026-12-17-pre-002-checkpoint.md). |

## Execution Rules

- One task at a time: IN_PROGRESS, REVIEW, then DONE only after all applicable acceptance criteria pass.
- UE-dependent acceptance is recorded separately and is never replaced by standalone tests.
- Initial failure plus at most three retries; stop after the fourth failure, record BLOCKED and notify the user.
- No identity changes, skipped tests, or mocked physics acceptance. Commit each completed task, fetch and integrate upstream changes and required LFS objects, then push the task to GitHub as described in VERSION_CONTROL.md.

## Current Toolchain

Historical validation machine: CMake 4.4.4, VS2022 Build Tools, MSVC 19.44, Windows SDK 10.0.26100.0, Git and Git LFS; no UE acceptance on that machine.

Current machine (2026-11-30): UE 5.8.4 CL 58902052 at `E:\UE_5.8`; VS2022 Build Tools 17.14.45 at `E:\VS2022`, MSVC 19.44.35230, Windows SDK 10.0.26100.0, CMake 4.4.4 at `E:\CMake`, Git 2.54.0.windows.1, Git LFS 3.7.1, Node v20.13.1, .NET Framework 4.8 SDK/targeting pack verified. SDK uses the installer-required existing C-drive kit root; VS/shared/cache/CMake use E. `fnd002-ue-final` configure and Debug/Release build/CTest all exit 0, 94/94 each. FND-002 project generation, both UE Editor configurations and actual GUI/five-DLL audit passed; English engine startup smoke 429/429. Chinese-locale engine self-test issue is documented. Actual game resource acceptance remains FND-003 onward. See [FND-002 acceptance](evidence/fnd002-20261130.md) and [environment history](evidence/new-machine-20261130.md).

## History

2026-11-09: UE5 and the C++ toolchain were unavailable under the old task definitions.
2026-11-10: C++ toolchain installed; old data tests built and passed in Debug and Release.
The earlier Unity/C# branch of the documents is superseded; no C# migration is being performed.

## Failure Ledger

- 2026-12-16 INT-010: The first Development PIE run exited 3 while routing a click. The test built a widget path with no virtual pointer entries. Retry 1/3 used one FWidgetAndPointer per widget and passed both configurations. See [details](evidence/int010-20261216.md).

- 2026-12-11 INT-001: Initial substring checks missed trailing data in the UE interaction log. Fixed UTF-8 termination and required exact lines. Retry 1 passed Development, but DebugGame reused an older binary because the copied source timestamp preceded the object. The driver rejected it (exit 1). Retry 2/3 recompiled the verified source, relinked the DebugGame plugin and passed. See [details](evidence/int001-20261211.md).

- 2026-11-30 FND-004 fresh-clone Debug CTest: `physics_bundle_byte_match` failed, 93/94 and exit 8. The committed LF bundle was 2696 bytes; Windows text-mode output inserted 35 CR bytes, first difference at byte offset 105. Fix only the export CLI to preserve the serialized bytes with binary mode. The unchanged exact comparison passed 1/1, then a new build directory passed full Debug/Release 94/94. Original logs and byte diagnostics are indexed in [FND-004 acceptance](evidence/fnd004-20261130.md).

- 2026-11-30 FND-004 sandbox-only clone status: Git LFS filter subprocess failed with `sh.exe: fatal error - couldn't create signal pipe, Win32 error 5; fatal: the remote end hung up unexpectedly`. The same Git status is rerun in the already-authorized native execution context; no LFS rules disabled and no package changed. This is a sandbox subprocess permission failure, not an asset/hash regression.

- 2026-11-30 FND-003 first create command: PowerShell rejected an unquoted comma in `-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities` before starting Unreal (ParserError: Missing argument in parameter list). Quote the complete native option and retry; no asset creation or UE test had run. Diagnostic: build-evidence/fnd003/create-a0/launch-error.txt.

  First actual UE script run (create-a1) exited -1 at the existing Maps directory: UE5.8 EditorAssetSubsystem::MakeDirectory returns false for an already-existing directory (installed source lines 1495-1508), rather than an idempotent success. Guard creation with DoesDirectoryExist and still require all eight directories to exist. No sample package was created before this failure; full traceback preserved in create-a1/report.json and editor.log.

  Reload launch initially used an invalid PowerShell environment-variable identifier containing a hyphen (Unexpected token '-LocalDataCachePath'); no UE process started. Set the process environment using Environment.SetEnvironmentVariable instead; wrapper reload then exited 0 with no warnings/errors. Diagnostic: build-evidence/fnd003/reload-launch-error.txt. GUI log counting also initially matched successful test names containing Error; severity-anchored matching confirms 429 successes and zero failure messages, without changing tests.

- 2026-11-30 FND-002 documentation validation helper: one task-count check omitted explicit UTF-8 and Python used the Windows GBK default, raising UnicodeDecodeError before counting. Correct the helper to read UTF-8 explicitly; no Markdown bytes were rewritten and no core/UE test failed. Original diagnostic recorded under build-evidence/fnd002-a3/doc-validation-failure.txt.

- 2026-11-30 FND-002 editor startup: real Chinese-locale editor opened, responded, loaded all four Snooker DLLs and EnhancedInput, but startup logged 13 `LogAutomationTest: Error: Condition failed`. Installed engine source shows UnifiedError smoke tests compare localized messages against hard-coded English strings (`Core/Tests/Experimental/UnifiedError/UnifiedErrorTests.cpp:485` etc.), while the zh-CN log contains translated messages. Preserve the original startup log and window/module audit; perform an English-culture process comparison without editing engine source, expectations, project culture settings or skipping tests. Original evidence: build-evidence/fnd002-a2/editor.log and editor-audit-zh.json. Editor/module acceptance remains in progress until the comparison is assessed.

  Resolved for reproducible acceptance: the same full GUI executable with process-only `-Culture=en` passed all 429 startup smoke tests (14 UnifiedError tests), zero automation errors; final configuration recheck also 429/429. No engine changes or test skips, and Chinese UI is not claimed fixed. Final window/DLL/config audit: build-evidence/fnd002-a3/editor-audit.json and editor-summary.json. All explicit FND-002 acceptance conditions now pass; task DONE.

- 2026-11-30 NetFxSDK: actual UE generation requires .NET Framework SDK for SwarmInterface. Direct VS bootstrapper elevation was canceled; retry through a visible PowerShell administrator helper was also canceled before the helper/installer ran. The latter wrapper printed an empty exit code after Start-Process failed, so its shell exit 0 is NOT an install success; no SDK install-status file or registry installation exists. Prepared E:\Install-NetFxSDK.cmd/.ps1 with explicit failure propagation and Microsoft-signature checks. Stop for the user's external Windows administrator confirmation (not four repeated compiler failures); FND-002 BLOCKED. No further UAC retries or dependent tasks.

- 2026-11-30 FND-002 first real project generation: official selector associated `5.8` with the installed UE 5.8.4 root (exit 0), UBT generation exited 0 but reported invalid SnookerEditor shared build settings and missing NetFxSDK for SwarmInterface. Not accepted as a successful target validation. Pin both targets to the actual UE5.8 BuildSettingsVersion.V7 / Unreal5_8 include order; add official .NET Framework 4.8 SDK/targeting-pack components to the existing VS2022 instance. Generated .slnx/.vsconfig are ignored. Original output: build-evidence/fnd002-a0/generate.txt.

- 2026-11-30 SDK location: VS installer accepted E-drive shared/cache paths but installed SDK under the existing C-drive kit root. After the core passed Debug/Release 94/94, attempted official SDK uninstall/reinstall with explicit `/installpath E:\WindowsKits\10`. Uninstall exit 0; reinstall exit 1001: `Cannot set the path ... because another installation has already been detected`, requiring the previous `C:\Program Files (x86)\Windows Kits\10\`. This is the user's permitted mandatory-C exception. Restoring the same signed SDK from E-drive cache to its required root; no registry override or removal of pre-existing components. Logs: build-evidence/new-machine-tools/sdk-install-E.log and E:\ToolDownloads\sdk-restore-C.log.

- 2026-11-30 new-machine-core-a1: Debug `baseline_pocket_cases` failed with `FAIL entry initial fixture changed`. New machine system Git setting `core.autocrlf=true` checked out LF serialized fixtures as CRLF; the entry fixture equals its Git blob after newline conversion only (SHA256 evidence in build-evidence/new-machine-tools/newline-diagnosis.json). Add repository data LF checkout policy; wait for the original CTest run to finish, then restore affected fixtures from unchanged Git objects and rerun both configurations. No baseline regeneration, tolerance changes or global Git changes.

  Original run finished Debug 93/94, CTest exit 8 (script exit 1), Release not reached. Two in-place `checkout-index --force` restoration attempts retained stat-matching files and failed raw-byte assertions before any directed test. A fresh checkout under a generated prefix used the staged LF attributes correctly; verified all 15 small pocket fixture files against unchanged HEAD blobs, then restored those exact bytes. No CSV read or rewritten, no data diff. Original `baseline_pocket_cases` directed CTest passed 1/1, exit 0. Full retry `new-machine-core-a2` running; evidence in `build-evidence/new-machine-tools/newline-restoration.json`.

- 2026-11-30 new-machine-core: first attempt exited 1 with `Pass -CMake with an installed cmake.exe path` before configure. PATH/default installs/VS registration/SDK Include checks also found no usable VS2022/MSVC/Windows SDK. External toolchain installation or actual custom paths are required; no blind retries or dependent UE work. Full error, resolved clone/LFS execution restrictions and recovery commands: [new-machine evidence](evidence/new-machine-20261130.md). FND-002 remains BLOCKED; prior-machine 94/94 results do not count as current-machine acceptance.

- PHY-018 run p18: first Debug run 45/46. Constructed jaw test used an endpoint-only analytic expectation although the slanted segment interior contacted earlier. Retry 1 separates endpoint and perpendicular-segment analytic fixtures, without loosening tolerance or changing the sweep solver. Original failure retained in build-evidence/p18.

- PHY-017 first run p17: core_cushion_response failed expected side-spin sign. Bottom rail normal is +Y, lever -Y, positive Z spin yields +X slip and therefore -X friction. Corrected test sign and added an analytic tangential impulse assertion. Solver not altered; retry 1 passed Debug/Release 41/41. Original failed Debug evidence retained.

- DAT-007 initial run g7: Debug CTest 37/39, training geometry rejected conflicting table rail height 0.035 m versus referenced material 0.032 m. Training fixture corrected to 0.032 m, version table-training-v2. Retry 1 (g7r1) passed Debug/Release 39/39. Review then found inverted transition-normal tangent signs; corrected and added orthogonality/unit-normal tests; g7normal passed Debug/Release 39/39. Initial failure evidence retained.

- PHY-010 CLI patch transport: initial CMake diagnostic newline broke generated patch; retry 1 applied. PHY-011 patch transport: first status hunk was out of order; retry 1 split status and implementation. Neither was a numerical test failure.

- COR-006 single-ball CLI: first run hit the 120 s guard because fixture spin 1 rad/s at 0.005 rad/s^2 needs about 200 s to decay. Retry 1 uses a short-run fixture spin of 0.1 rad/s; solver coefficients and timeout guard are unchanged. The failed run is retained in build-evidence/cor006-single-ball.

- PHY-005 patch: first implementation insertion context did not match; state/declaration were already applied. Retry 1 adds a separate implementation file and tests; no missing implementation is counted as passed.

- Patch transport: two failures (path expansion, multiline argument); third attempt succeeded using UTF-8 native process arguments. No source/test failure was concealed.
- Verification script: execution policy blocked first invocation; second invocation with process-only Bypass succeeded. No system policy modified.
- FND-006: first CTest run failed because its file path contained an accidental control character; corrected test argument, retry 1 passed.
- COR-002: oversized patch failed to start; retry 1 with per-file patches succeeded.
- Parser repair: first patch had out-of-order status context and was rejected before changes; retry 1 split into small patches.
- Parser tests: first Debug run found a literal decimal expectation incompatible with max_digits10 formatting. Retry 1 uses exactly representable 1.5 and still checks invariant decimal point and full snapshot round trip.

- PHY-020 run `phy020-a0`: initial Debug/Release attempt exposed three issues: invalid fault records for malformed snapshots, fault state lost through transactional service copy, and the PHY-018 jaw fixture violating the new cloth safety check.
- PHY-020 retry 1 `phy020-a1`: compile failure because `PhysicsFault.cpp` omitted `<set>`; corrected, but the full run still found the same jaw fixture compatibility issue.
- PHY-020 retry 2 `phy020-a2`: fault-specific tests passed and bundle regeneration passed; only the PHY-018 jaw assertion remained because the test expected a negative tangent velocity that the configured jaw geometry did not produce.
- PHY-020 retry 3 `phy020-a3`: narrowed `LeftTable` to `OnCloth/Ejected` states; all fault tests and other regressions passed, but the jaw assertion still failed. Per execution rules, PHY-020 is now BLOCKED after the initial failure plus three retries. Do not start PHY-021 until the jaw fixture/response contract is corrected and a fresh Debug/Release run passes.

## Evidence (2026-11-10)

- PHY-018: Test-Current.ps1 -Run p18r1, exit 0; Debug/Release 46/46. Generated finite pocket geometry, jaw endpoint/interior contact, slope, bottom, high-speed cases, finite misses, malformed geometry, initial overlap and verified rebound passed. Initial endpoint timing expectation was corrected in retry 1; original failure retained. No scoring/pot event is emitted by contact query.

- RUL-003: Test-Current.ps1 -Run r3, exit 0; Debug/Release 44/44. Actual 22-ball opening factory, explicit breaker/frame, repeated restart after dirty scores/positions, resting cloth snapshot and unchanged invalid restart tested. Not a running match, score processor or save/replay service.

- RUL-001: Test-Current.ps1 -Run r1, exit 0; Debug/Release 43/43. All four phases with nondefault player/scores/flags saved, restored and printed; invalid enum/phase/red count/boolean/unsigned overflow/truncation/tail rejected without altering output. No scoring, transition, FreeBall or Miss rule implementation claimed.

- DAT-008: Test-Current.ps1 -Run d8, exit 0; Debug/Release 42/42. Explicit file-driven six color spots/rack layout generates exactly 15 reds+six colors+cue, repeated 100 times with byte-identical results; radius containment, nonoverlap, canonical ID sorting, training fixtures, occupied reset/missing spots/duplicate IDs invalid cases tested transactionally. No match scoring or official alternative-spot precedence claimed.

- PHY-017: Test-Current.ps1 -Run p17r1, exit 0; Debug/Release 41/41. Real generated finite rail contacts, normal restitution, analytic side-spin friction impulse, energy, separating no-op, stale normal/material rejection and saved one/two-rail contact reconstruction passed. Full-table stepping, CCD and complete replay remain unimplemented. Initial p17 failure is retained; retry 1 succeeded.

- PHY-016: Test-Current.ps1 -Run p16, exit 0; Debug/Release 40/40. Finite endpoint misses, face/top-edge distinction, transition contact, diagnostic-only pocket gap boundaries, stable output order and transactional invalid queries tested. Current-position query only; no high-speed cushion CCD or full top-face model claimed.

- DAT-007: Test-Current.ps1 -Run g7normal, exit 0; Debug/Release 39/39 after height conflict fix and transition-normal orthogonality correction. Generated two actual SVG files, rendered using local headless Chrome and inspected build-evidence/g7-images/standard.png and training.png. Tested configuration changes, deterministic regeneration, profile/height/size mismatch, duplicate profiles and transactional failure. Partial engineering fixtures, not calibrated six-pocket geometry or UE mesh creation.

- PHY-014: Test-Current.ps1 -Run p14, exit 0; Debug/Release 35/35. Two real TOI/response contacts through three balls, rich state/diagnostic file round trip, order, no-op exclusion, corrupted state/energy rejection and transactional failure tested. Independent event log, not integrated full ShotRecord replay.

- PHY-013: Test-Current.ps1 -Run p13, exit 0; Debug/Release 34/34. Actual profile file loading, TOI-split 1000 m/s head-on impact, equal/unequal mass, thin/slow/spinning contacts, momentum/angular momentum/energy and separating no-op tested. Invalid material/contact errors preserve both balls and diagnostics. No full multi-ball service or overlap correction claimed.

- PHY-012: Test-Current.ps1 -Run p12, exit 0; Debug/Release 33/33. Query hit/no-hit/error semantics, 1000 m/s crossing, first-contact separation, reverse ordering, tangency/miss, initial overlap, zero horizon and 500 analytic contacts tested. This is TOI query acceptance, not a completed nonpenetrating physics service.

- PHY-011: Test-Current.ps1 -Run p11, exit 0; Debug/Release 32/32. High-speed sweep, 1000 seeded constructed contacts, stable pair ordering, duplicate IDs and overflow/negative-horizon transactional rejection tested. Constant velocity per substep; rebuild after force/impulse changes.

- PHY-009/010: Test-Current.ps1 -Run p10-cli, exit 0; Debug/Release 31/31. Core analytic impulse/momentum/energy, high/low/left/right rotation, speed scaling, capped impulse, zero-speed no-op and invalid/moving target rejection passed. File and ShotRecord CLI entries produce byte-identical struck snapshots, cloth CSV and settled snapshots. No UE input/collision/full replay claim.

- PHY-009 input stage: Test-Current.ps1 -Run p9, exit 0; Debug/Release 29/29. File round trip, transverse coordinates, metric/normalized offset agreement, finite direction, ball/profile IDs and cue bounds tested. Multi-entry simulation not yet accepted; see PHY-010.

- DAT-006: Test-Current.ps1 -Run d6, exit 0; Debug/Release 28/28. Two file presets enforce distinct pullback/speed/offset limits, tip reach is bounded, config-v2 and embedded ShotRecord persist all new cue fields. Unsupported config-v1 is explicitly rejected. No rule state changes or UE import claimed.

- DAT-005: Test-Current.ps1 -Run d5, exit 0; Debug/Release CTest 27/27. Two profile files resolve table IDs/opening/depth, round-trip and reject invalid jaw/bottom/capture/ejection values, truncation and tail without changing output. No pot/ejection simulation or UE import claimed.

- DAT-004: Test-Current.ps1 -Run d4, exit 0; Debug/Release CTest 26/26. Two on-disk presets resolve table cushion IDs, round-trip with classic locale and reject bad bounds/schema/truncation/tail transactionally. This is parameter acceptance, not cushion collision or UE import.

- PHY-008: Test-Current.ps1 -Run phy008-sleep, exit 0; Debug/Release 24/24. Persistent timer round trip, no early sleep, stable sleeping state, wake, displacement and angular guards, invalid input and equal 30/60/120 FPS settled states tested. No claims of collision wake/service integration.

- PHY-007: Test-Current.ps1 -Run phy007-motion, exit 0; Debug/Release 23/23. High-speed no-spin ball does not instantly roll, real contact updates cause one transition, threshold-band noise preserves mode and classification leaves ball state unchanged. Classifier mode is caller-owned/diagnostic and is NOT currently a hidden solver state influencing snapshot continuation.

- PHY-006: Test-Current.ps1 -Run phy006-angular, exit 0; Debug/Release 22/22. Follow/backspin produce opposite contact torque and linear response, left/right spin decays symmetrically to zero without translation, composition applies sliding only once. This is velocity integration, not rendered orientation or empirical calibration.

- PHY-004/005: Test-Current.ps1 -Run phy005-rolling, exit 0; Debug/Release 21/21. Solid-sphere sliding reaches rolling, rolling resistance then reaches exactly zero velocity/spin for the no-initial-spin case; no reversal or energy increase. Rolling stopping distance compared with v^2/(2*mu*g) at an explicit 0.005 m integration tolerance; two coefficients give monotonic distance. Not empirical calibration.

- PHY-004: Test-Current.ps1 -Run phy004-sliding, exit 0; Debug/Release 20/20. Analytic initial deceleration, contact rolling limit 5/7 v, energy nonincrease, zero coefficient, tiny speed and invalid time tested. Sliding alone must not dissipate pure rolling; stop acceptance remains pending rolling integration, not misreported DONE.

- DAT-003: Test-Current.ps1 -Run dat003-cloth, exit 0; Debug/Release 19/19. Tested independently switchable versioned cloth conditions, friction and sleep thresholds; friction behavior acceptance follows PHY-004. No UE asset test performed.

- COR-005: Test-Current.ps1 -Run cor005-record, exit 0; Debug/Release 18/18. Real file save/reload preserves config/input/ordered events/final state. Rejects version mismatch, reversed events, invalid ball references, bad input limit, truncation and tail; output remains unchanged. Schema fixture is explicitly not a simulated shot.

- PHY-003: Test-Current.ps1 -Run phy003-snapshot, exit 0; Debug/Release 17/17. Mid-step file restore and continued 600 frames yield exact ball/clock state. V1 is explicitly rejected because it omits clock state. Current solver-state coverage only, not complete shot replay.

- PHY-002: Test-Current.ps1 -Run phy002-clock, exit 0; Debug/Release 16/16. Compared actual BallState updates at 30/60/120 FPS, tested 120/240/480 Hz, half-step residue, debt continuation, restoration and invalid inputs. No friction/collision model claimed.

- PHY-001: Test-Current.ps1 -Run phy001-state, exit 0; Debug/Release 15/15. Verified standalone DAT-001 output used under development plan section 7.0, not a nonexistent DataAsset. No UE state dependency exists.

- FND-001: powershell -NoProfile -ExecutionPolicy Bypass -File Tools/Verify-Standalone.ps1 -Run fnd001-source-copy; exit 0. Independent source copy in build-evidence/fnd001-source-copy/source, configure/build-Debug/build-Release/test-Debug/test-Release.txt alongside it. CTest 1/1 in each configuration.
- FND-003: PowerShell checked eight resource README locations and rejected source extensions under Content; exit 0. No real UE assets validated.
- FND-004: git lfs install --local and git lfs version; exit 0. No commit or user identity was created.
- FND-004: git check-attr confirmed LFS for .uasset/.umap; git check-ignore confirmed plugin Binaries/Intermediate and build evidence excluded, exit 0. Clean clone/LFS remote recovery not verified.
- FND-005: Verify-Standalone.ps1 -Run fnd005-units, exit 0; Debug and Release CTest 2/2. Evidence in build-evidence/fnd005-units. Contract includes position, polar/axial vector and rotation matrix basis mapping, not UE runtime validation.
- FND-006: Test-Current.ps1 -Run fnd006-log-retry1, exit 0; Debug/Release CTest 3/3. Original failure retained in build-evidence/fnd006-log; retry logs in build-evidence/fnd006-log-retry1. Retry 1 succeeded.
- FND-007: Test-Current.ps1 -Run fnd007-exit, exit 0; Debug/Release CTest 4/4. UnitsFailureExit checks an actual wrong numeric expectation (expected exit 1), not a skipped or inverted physics test. FND-008 remains TODO pending FND-006 acceptance.
- COR-001: Test-Current.ps1 -Run cor001-public-headers, exit 0; Debug/Release CTest 5/5. Vec2d/Vec3d, quaternion rotations, transforms, SI/ID/time aliases and invalid math inputs validated. FSnookerVector3 remains a compatibility alias, not a second vector implementation.
- COR-002: Test-Current.ps1 -Run cor002-targets and Verify-Standalone.ps1 -Run cor002-clean-copy; exit 0, Debug/Release 7/7. PhysicsCore, RulesCore, Tests, Tools separately built (exit 0). Evidence: build-evidence/cor002-clean-copy and build-evidence/cor002-targets. No complete scoring or solver claimed.
- Parser safety repair: Test-Current.ps1 -Run parser-safety-retry1, exit 0; Debug/Release 8/8. Tests cover truncated tokens, invalid enums, negative/overflow integer fields, excessive counts, header/trailing junk, locale-invariant round trip and unchanged output after failure. This does not complete PHY-003 or replay.
- COR-003: Test-Current.ps1 -Run cor003-runner, exit 0; Debug/Release 10/10. Runner loads validation-v1 parameters and real snapshot parser, checks empty state and quaternion calculation; nonempty physics is explicitly unsupported pending solver. Negative-input test expects rejection, not physics success.
- COR-004: Test-Current.ps1 -Run cor004-config, exit 0; Debug/Release 12/12. Shared schema/default file and CoreConfig loader tested for valid input, round trip, resource limits, invalid version, truncation and unchanged output. CLI reads the same file. UE consumption not tested. Historical whole-parent gating was subsequently superseded by the section 7.0 standalone dependency interpretation below.
- FND-002: Node JSON/module-path check exit 0 (structure only). Default Epic install/manifest and editor command lookup found no available engine. Missing editor/UBT prevents real Development/DebugGame acceptance. No repeated engine install attempts made.
- DAT-001: Test-Current.ps1 -Run dat001-file, exit 0; Debug/Release 13/13. Public BallDefinition and compatibility alias share one implementation; eight ball types persisted/restored/printed. No DataAsset import is claimed; standalone consumers use the verified C++ data output under section 7.0.
- DAT-002: Test-Current.ps1 -Run dat002-table, exit 0; Debug/Release 14/14. Two explicit table fixtures change dimensions without code, persist cushions/pockets/spots/placements, reject bad bounds/duplicate IDs/truncation/tail. Fixtures are partial engineering data, not full calibrated six-pocket geometry. Actual UE loading is unvalidated.

## Remaining Acceptance and Next Work

- DONE: FND-001, FND-005; COR-001, COR-002, COR-003, COR-005; PHY-001 through PHY-017; DAT-007/008; RUL-001/003/004 (28 task IDs). Individual evidence is recorded above; no milestone or project completion is claimed.
- FND-002/003 require actual engine compilation and example assets; engine absence is an external blocker, not a fourth-failure retry case.
- FND-004 still needs authorized initial commit and recoverable clone/LFS data. Attributes and local hooks alone do not prove recovery.
- FND-006/007 require actual UE forwarding/test verification before whole mixed-task acceptance. FND-008 remains TODO; portable logging output can support future independent debug configuration, while UE acceptance remains outstanding.
- COR-004 and DAT-001/002/003 retain whole-task REVIEW for UE acceptance. DEVELOPMENT_PLAN section 7.0 explicitly permits standalone consumers of their verified independent outputs. This supersedes earlier overly strict whole-parent gating; no UE acceptance is bypassed.
- COR-006 is REVIEW; DAT-003 is REVIEW. Unlisted DAT/PHY/RUL tasks remain TODO; existing preparation structs and score lookup do not complete them.
- No failure path reached four failures during this pass. Failures and successful retry evidence above remain visible. No automatic commit was created.
- Final source copy before PHY-001: Verify-Standalone.ps1 -Run final-source-copy, exit 0; Debug/Release 14/14, all five stage exit codes 0.
- PHY-001 status update patch had an out-of-order context failure; retry 1 replaces the small status document after verifying contents. No code was reverted.

## Current Stage Evidence

- PHY-008: Test-Current.ps1 -Run phy008-sleep, exit 0; Debug/Release 24/24 (sleep timing, wake guards and identical settled state).
- COR-006 partial: Test-Current.ps1 -Run cor006-single-ball-retry1, exit 0; Debug/Release 25/25. Node tests/trajectory-data.cjs build/trajectory.csv passed: 4381 actual rows, final step 4380, settled at 18.25 s with zero linear/angular velocity. No collision/pocket events are fabricated.
- Viewer: node tools/verify-viewer.cjs retry 1 passed in local Chrome; canvas 46 distinct sampled colors, previous/next/play functional, no JS exceptions, no desktop/mobile horizontal overflow. Evidence build-evidence/viewer-1794301328433/{desktop.png,mobile.png,result.json}.
- Viewer tooling failures: initial patch generation failed on nested template syntax; retry 1 applied. First browser verification invocation failed before browser startup due to regex escaping; retry 1 using string address parsing passed. Playback fractional-time loss was found and corrected before browser verification.

## Latest Clean Acceptance

- Command: powershell -NoProfile -ExecutionPolicy Bypass -File tools/Verify-Standalone.ps1 -Run st2. Final exit 0. Fresh independent source copy; configure, build-Debug, test-Debug, build-Release, test-Release all exit 0. Debug and Release CTest each 25/25. Logs and stage exit codes: build-evidence/st2.
- Prior attempt -Run standalone-stage-acceptance configured successfully but Debug failed with MSVC C1090 PDB API error code 3 (exit 1). Disk space was sufficient, no active cl/MSBuild found; retry 1 in a shorter fresh evidence directory succeeded without changing source or compiler settings. Path length or transient PDB failure suspected, NOT conclusively diagnosed. Original logs retained; no fourth-failure threshold reached. Prefer short run names for MSVC evidence directories.
- node tests/trajectory-data.cjs build/trajectory.csv: exit 0; parser rejection cases and actual generated 4381-row trajectory verified. This is separate from the 25 CTest cases.
- No UE compilation, clone/LFS server recovery, full cue/collision/pocket simulation or complete game acceptance was performed. COR-006 remains REVIEW.
- Historical next-work note superseded below: DAT-004/005/006 standalone portions and PHY-009 through PHY-015 have now been implemented and verified. Unstarted tasks are not marked IN_PROGRESS.

## Continuation Evidence: Profiles, Cue and Ball Contacts

- Final independent source-copy acceptance: powershell -NoProfile -ExecutionPolicy Bypass -File tools/Verify-Standalone.ps1 -Run c3; exit 0. Configure, Debug build/test and Release build/test all exit 0; CTest 36/36 in BOTH configurations. Evidence build-evidence/c3/{configure.txt,build-Debug.txt,test-Debug.txt,build-Release.txt,test-Release.txt,exit-codes.txt}. This supersedes the earlier 25-test stage, not its historical failure ledger.
- This continuation added seven DONE task IDs: PHY-009 through PHY-015. Overall recorded DONE count is 21. DAT-004/005/006 remain REVIEW for outstanding UE assets. No numerical test failure or build retry was needed in this continuation; two patch-format failures each succeeded on retry 1, as recorded above.
- Cross-entry additional check: Node CSV parser accepted build/shot-entry-Release/files.csv (476 rows, settled at 1.9791666666666667 s). SHA256 matched for files.csv/record.csv in both local Debug/Release builds. This fixed center-strike experiment is not cross-platform determinism, a real-table measurement or full shot replay acceptance.
- Historical next-step note superseded by this continuation: DAT-007/008, PHY-016/017 and RUL-001/003/004 are now implemented with separate evidence. Unstarted tasks stay TODO.

- DAT-004/005/006: runs d4/d5/d6, all stage exit codes 0; Debug/Release CTest 26/27/28 respectively. Whole tasks REVIEW pending actual UE DataAssets. Profiles are engineering examples, not calibration.
- PHY-015: Test-Current.ps1 -Run p15, exit 0; Debug/Release 36/36. 1000 resting queries/responses produce no events; separation produces none, approach produces one, repeat response produces no duplicate. Gap/velocity relation and overlap/invalid input tested.
- Command setup failures during this continuation: two rejected patch formats (PHY-010 CLI newline, PHY-011 out-of-order status context), each resolved on retry 1. No CTest failure or fourth-failure threshold in this continuation so far; older stage failures remain in the ledger.
- Next work after stage acceptance: DAT-007 parameter-driven table geometry/visualization, then PHY-016/017 cushion detection/response. Full-table chronological collision stepping and replay schema integration are still unimplemented; do not infer completion from pair tests.

## Continuation: Geometry, Cushion, Placement and Initial Rules

- Final independent source-copy verification: powershell -NoProfile -ExecutionPolicy Bypass -File tools/Verify-Standalone.ps1 -Run c4; exit 0. Configure, Debug build/test, Release build/test all exit 0. CTest 45/45 in each configuration; see build-evidence/c4/{configure.txt,build-Debug.txt,test-Debug.txt,build-Release.txt,test-Release.txt,exit-codes.txt}. Clean Debug test time 3.50 s, Release 2.23 s. No UE build or playable-game acceptance implied.
- Pure-core scan: 60 C++ header/source files contain no prohibited Unreal headers or control characters. Structural scan only, separate from compilation/tests. DEVELOPMENT_PLAN.md and EXECUTABLE_TASKS.md SHA256 unchanged from start of this continuation. No Git commit or identity change performed.

- RUL-004: Test-Current.ps1 -Run r4, exit 0; Debug/Release CTest 45/45. Red, each nominated color, color after last red, each final-color cursor, finished state, read-only behavior and transactional invalid/unsupported FreeBall cases tested. No first-contact judgement or scoring processing claimed.
- New DONE task IDs in this continuation: DAT-007, DAT-008, PHY-016, PHY-017, RUL-001, RUL-003, RUL-004 (seven IDs). Prior count 21; current total 28 at that checkpoint. Subsequent PHY-019 and RUL-004 status updates make the current exact DONE count 29; passing-test count is not task count.
- Two initial validation failures retained: geometry training fixture/material height mismatch (retry 1 passed); cushion side-spin test expected the wrong friction sign (analytic correction, retry 1 passed). Transition normal signs were additionally corrected during review and retested before DAT-007 completion. No path reached four failures.
- Next physics work: PHY-018 pocket continuous geometry detection, PHY-019 pot/ejection state and schema extension before they affect snapshots. RUL-002 needs actual pot-state outputs; no made-up physics result is used to unlock scoring. RUL-005/006/007 etc. remain TODO. UE-dependent acceptance remains outstanding.


- PHY-019 initial p19: Debug CTest 46/47. Test incorrectly supplied repeated jaw contact after entering InPocket; retry 1 changes only that call to inside-pocket observation with no contact. Original failure retained.
- PHY-019 retry 1 revealed repeated `HasReturnedToCloth` on an already Ejected state emitted Recovery repeatedly. Fixed transition event edge and queued retry 2; state behavior, not test expectation, changed. Previous logs retained.

- PHY-018/019: Test-Current.ps1 -Run p19r2, exit 0; Debug/Release CTest 47/47. Pocket contact passed finite jaw/rim/slope/bottom sweeps, high speed, finite misses, overlap and verified rebound. Pocket state then passed AtMouth/InPocket/Potted/Ejected transitions, once-only event edge, wrong-pocket/invalid/potted recovery rejection. PHY-018 remains REVIEW because complete integration into the physics service and replay/state schema is not done; PHY-019 DONE is the standalone state machine only. Initial p18 timing expectation and p19 state edge failures are retained in the failure ledger; each fixed on first retry.


## 无 UE5 执行计划（2026-11-12）

背景：公司内网暂时无法安装 UE5。本节规划不安装 UE5 时可以完整完成的 36 项任务。完成后目标完成数为 65/121。原有英文记录保留不动。

### 第 0 步：版本基线

- 本仓库局部提交身份：nh511 / 219069329+nh511@users.noreply.github.com（未改全局配置）。
- 初始提交 3ee68cb（187 个文件），已推送到 https://github.com/nh511/Snooke.git 的 main 分支。build/ 和 build-evidence/ 不上传。
- FND-004 证据：推送后 GitHub 连接超时（github.com:443 TCP 不通），改为从同一提交 3ee68cb 本地克隆到 build-evidence/fnd004-clone/repo，运行 Verify-Standalone.ps1 -Run fnd004，exit 0，Debug/Release CTest 47/47。FND-004 仍为 REVIEW：UE 项目文件生成和插件还原尚未验证，远程克隆需要网络恢复后补测。

### 执行顺序

阶段 1 物理闭环：PHY-018（收尾）→ PHY-020 → PHY-021

阶段 2 回放和验证：REP-001 → VAL-003 → VAL-004 → VAL-009 → REP-002 → VAL-005 → VAL-006 → VAL-007 → VAL-008 → COR-006 → REP-003

阶段 3 规则：RUL-002 → RUL-005 → RUL-006 → RUL-007 → RUL-008 → RUL-009 → RUL-010 → RUL-011 → RUL-012 → REP-004 → RUL-015 → RUL-013 → RUL-014 → REP-005

阶段 4 稳定性：REL-004 → REL-002 → REL-006

阶段 5 AI：AIC-001 → AIC-002 → AIC-003 → AIC-004 → AIC-005

### 本轮不做

- 只能部分完成（以后做，届时最多到 REVIEW）：FND-008、VAL-001、VAL-002、REL-001、VAL-010。
- 依赖 UE5：FND-002、FND-003、COR-007 至 COR-010、REL-003、REL-005，以及 INT、CHA、PRE 全部 33 项。
- 已 REVIEW、只差 UE 部分：FND-004、FND-006、FND-007、COR-004、DAT-001 至 DAT-006。

### 关键设计约定

- 物理参数包 snooker-physics-bundle-v1：内嵌球桌、库边、袋口、球碰球、布面、球杆、重力、步长、几何设置和服务限值；参数包版本即快照 PhysicsParameterVersion。
- 六袋工程样例桌 data/table-six-pocket.snooker：4 角袋 + 2 中袋，闭合边界；工程样例，不是实测校准。
- 快照 v3：每球增加落袋状态；v2 快照读入时所有球视为在台面上。
- 整杆模拟：固定步内按时间顺序处理球碰球、碰墙、越过袋口线和袋内接触；同时事件（时间差 ≤1e-12 s）按固定顺序处理；只有碰到袋底才发 Potted，且只发一次。
- 故障码：NonFinite、Penetration、VelocityExplosion、Timeout、EventLoop、LeftTable、PocketEscape、SolverError；故障中断模拟并写出可重放故障文件。
- 规则：比赛状态 v2；规则参数 snooker-rules-v1（match/practice）；最低罚分 4。

### Miss 判罚策略（用户选定：有直线可击才判）

比赛模式下同时满足以下三条才判 Miss：犯规原因是没有先碰到目标球；击球前至少有一个目标球两侧都能直线击到；击球方不需要对方做斯诺克就能追分。练习模式不判 Miss。判 Miss 后对方可选择从当前位置打，或让犯规方恢复到击球前快照重打。不实现三次 Miss 判负。

### 执行和提交规则

- 每个任务：标记 IN_PROGRESS → 实现和测试 → Test-Current.ps1 -Run <任务号>-a<次数> 的 Debug/Release CTest 全部通过 → 更新状态和中文证据 → 本地提交 "<任务号>: <中文摘要>"。
- 每个阶段结束：Verify-Standalone.ps1 -Run stage<N> 干净副本验证，然后 git push origin main。
- 失败处理：找到根本原因再修；不靠放宽容差或修改期望值过测，除非有解析依据并写入失败台账。同一任务第一次失败后最多重试 3 次，仍失败则标记 BLOCKED、提交并推送已完成部分、停止并报告。推送失败按同样规则计数。
- 禁止：强制推送、修改全局 Git 配置、提交 build/ 或 build-evidence/。
- 所有参数都是工程值，基线是回归基线，不是实测结果。Debug 与 Release 结果差超过 1e-9 视为缺陷。

### 本计划执行记录

（按任务追加）

### PHY-018 收尾记录（2026-11-16）

- 状态：DONE（独立核心范围）；UE5 适配和完整多球物理服务不在本任务验收内。
- 产物：`PhysicsSnapshot` schema v3（每球 `PocketStateData`、袋口 ID、一次性落袋标记和事件游标）；v2 快照可迁移为全 `OnCloth` v3；`ClothProfile` 的 `snooker-cloth-v1` 文件格式；`snooker-physics-bundle-v1` 可复现参数包；六袋工程桌 `data/table-six-pocket.snooker`；袋口单球模拟服务 `PocketSimulation`。
- 行为验收：袋角接触产生反弹且不触发落袋；进入袋底后只生成一次 `Potted`；袋内中途序列化、恢复和不中断运行的状态/事件一致；从袋内越过袋口可恢复到台面；非法快照和非法服务恢复保持目标对象不变。
- 证据：`tools/Test-Current.ps1 -Run phy018-close-final`，Debug/Release CTest 各 50/50；包括六袋几何和物理 bundle 逐字节再生成比较。证据目录：`build-evidence/phy018-close-final/`。
- 边界：本次服务是袋口单球实验服务，不负责球碰球、库边和多球事件全局调度；这些保持 PHY-020/PHY-021 的后续工作。
- 重试记录：`phy018-close-a2` 首次加入六袋数据时失败，原因是布面文件测试参数路径和旧几何测试假设；`phy018-close-a3` 修复后因证据目录复用未执行，随后用 `phy018-close-a4` 完成验证；新增 bundle 后最终验证通过。没有达到第四次代码失败。

### PHY-020 恢复与验收（2026-11-18）

- 用户明确要求继续后恢复任务。本轮 `phy020-resume-a0/a1` 分别暴露错误的世界坐标法线判据和回台球仍跨布边时的出界误报；`a2` Debug/Release 51/51；新增独立进程重放后 `a3` Debug/Release 54/54，全部阶段 exit 0。
- 袋角轮廓在 z=0，球心 z=r 时水平掠过可能只是切触，不能据此要求切向速度反向。恢复 z=r/2 的实际袋口迎面接触夹具，逐事件断言 vn_before<0、vn_after>0 和 vn_after=-e*vn_before（1e-10），不是删除反弹验收或放宽容差。AtMouth 不是布面支撑态；OnCloth/Ejected 出界按球心判断，刚回台球体可跨边界。
- 修复故障测试辅助 lambda 未将失败传播至 main 的缺陷；之前仅凭旧专项测试 PASS 不能证明全部异常路径通过。现在八种故障码检查与序列化均由 CHECK 传播，测试还覆盖 NaN/Inf 诊断、球间穿透、失败步回滚、故障后拒绝继续、事件历史不误占下一个步的预算。
- 故障格式升级 snooker-fault-v2，仍可读取 v1。有效故障前检查点、原始坏状态诊断、嵌入参数包分开保存；不再把修补坏值后的状态称作可复现输入。无有效输入的 NaN/Inf 拒绝只提供诊断，不承诺通过文本重新注入 NaN。
- snooker_fault_replay 分别从 physics-fault.txt、physics-timeout.txt、physics-eventloop.txt 独立进程读取并重算，同一故障码、步号和完整故障记录逐字节相同。自动测试通过，不依赖 UE。
- 本任务不等于 REL-004 的完整故障包收集系统，也不等于 PHY-021 的多球调度验收。证据保留于 build-evidence/phy020-resume-a3/。

### PHY-021 实现和验收（2026-11-18）

- 新增 ISnookerPhysicsService/CreatePhysicsService 和 snooker_simulate；BeginShot、Step、IsSettled、GetEvents、SaveSnapshot、RestoreSnapshot 可完成独立整杆计算。球对、库边、袋角、越口和袋内事件按最早时刻重建查询，状态按 ID 规范化；稳定事件游标跟随快照。
- 修正六袋工程桌为 6 条库边；参数包 v2 增加 RequireClosedBoundary。生成器连接真实库端与袋角外端，以虚拟袋口边做拓扑检查，拒绝断开、多回路、自交轮廓；虚拟袋口边不参与碰撞。服务拒绝未开启闭合验证的参数包。
- 台面采用不跳球模型：碰球/碰库产生的竖直速度由支撑吸收；库面和袋角按二维有限墙做 CCD，袋内仍为有限三维接触和分步重力。不是精确加速度 CCD，不是实测校准。
- phy021-a0 发现碰球切向冲量产生下向速度；a1 补台面约束后双配置 55/55。a2 加闭环、事件序列/FPS 对比通过；a3 的 CLI 比较发现 22 个 CR 字节差异，归因 Windows 文本模式，改二进制 LF 后 phy021-final 双配置 56/56。phy021-pot 又补真实 22 球训练局面的碰球→进袋→球停，双配置 56/56。
- 22 球开局中途恢复的后续事件及终态逐字节相同；30/60/120/144 FPS 事件和终态相同。高速 3 球连续碰撞同一步正确排序；带旋转两库、袋内捕获、失败输入状态不变和终局去重通过。独立进程 CLI 与 API 终态逐字节比较通过。
- 跳过完全无相对平移的球对及零平移球的墙/袋口查询；移动球撞静止球仍检测。Debug 核心服务测试由约 231 s 降到约 29 s，CLI 约 14 s；未改变物理阈值。
- 完整 record.shot/JSON/CSV 属 REP-001/VAL-003，当前简版 events.txt 不能替代完整单杆记录。
- 阶段 1 干净副本验证：Verify-Standalone.ps1 -Run stage1-n18，configure/Debug build/Debug test/Release build/Release test 全部 exit 0，双配置各 56/56，无跳过；本地最终 phy021-pot 亦双配置 56/56。Debug/Release 开局 final.snapshot 和 events.txt 的 SHA-256 分别一致。
- 当前 DONE=32/121、REVIEW=11、BLOCKED=2（UE）、TODO=76。阶段 1 已完成，准备提交并按授权推送；尚无 UE 安装/编译或实测校准结论。

### REP-001 验收（2026-11-18）

- PhysicsShotRecord/snooker-shot-v2 内嵌真实 PhysicsBundle v2、初始快照 v3、ShotInput、逐事件完整数据、终态和 Settled/fault 结果。旧 ShotRecord v1 保留，不静默升级成可回放记录。
- snooker_simulate 写出 record.shot；独立 CLI 的真实 22 球记录逐字节往返，缺块、未知版本、乱序事件、球/库/袋引用、负冲量、球属性变化和游标不一致均拒绝，失败不改目标。属于格式验收，重新运行物理与结果比对仍属 REP-002。
- Test-Current.ps1 -Run rep001-a0，Debug/Release 56/56（格式测试在 physics_service_cli 中调用），全部 exit 0。阶段 1 已推送 c073b11；阶段 2 按计划结束时推送。

### VAL-003 验收（2026-11-18）

- snooker_simulate 生成 record.shot、trajectory.csv、result.json、viewer.json、events.txt 和 final.snapshot。CSV 每固定步采样所有球，JSON 内嵌参数包、初终完整快照、输入、事件、库边和袋口几何。
- Test-Current.ps1 -Run val003-a1，双配置 56/56；Node 独立 JSON.parse/CSV 解析器检查行数、步号、ID、时间、事件各字段、终态和快照一致。22 球开局得到 233244 行、13 事件；完整轨迹约 23.5 MB，仅在 build 下，不提交为基线。
- 配置阶段必须找到 node，否则失败，不跳过导出验收。输出目录必须为空，错误运行不覆盖上一轮成功结果。val003-a0 是补丁传递失败后的旧版回归，不作为本任务验收；未删历史证据。短杆基线限制为每文件小于 1 MiB。

### VAL-004 验收（2026-11-18）

- 新建 data/baselines/center，真实 Release 中杆输入 0.2 m/s：475 步/1.9791666666666667 s 后静止，476 行 CSV、3 事件，终点 x=0.14873083962918993 m，CSV 57685 字节。参数包与输入/快照/完整记录一并关联，不是实测值。
- tools/compare.cjs 按步序逐字段比较，连续浮点容差可选，离散字段精确比较；首次偏差报告 step、ball、field、expected、actual。baseline_center 重算基线要求 1e-9 内一致，另将杆速增加 1e-6，要求 FAIL 且给出第一处差异。
- Test-Current.ps1 -Run val004-a0，Debug/Release 57/57，全部 exit 0。新建基线原因：统一服务首次中杆短程回归；后续更新必须说明原因，不用生成值替换失败期望。

### VAL-009 验收（2026-11-18）

- tools/compare.cjs 支持 CSV 或结果目录。目录比较先逐步轨迹，再参数/事件/终态 JSON；连续值容差可选，ID/步号/序号/状态精确比较，默认容差 0。首差异报告字段与数值，轨迹/事件还带步号和球。
- comparator_contract 人为扰动轨迹 x、事件时间/序号、速度和袋口状态，要求 FAIL；同输入重复运行目录要求零容差 PASS。Test-Current.ps1 -Run val009-a0，双配置 58/58，全部 exit 0。
- 交叉比较实际 Debug/Release 目录：中心短杆 476 行/3 事件、22 球开局 233244 行/13 事件，轨迹+事件+终态默认容差 0 均 PASS。本机/本工具链结论，不宣称跨平台逐位确定性。

### REP-002 验收（2026-11-18）

- ReplayShot/snooker_replay 从记录实际参数、快照、输入重新模拟，每次生成事件立即与记录比较，最终快照逐字节比较，不把已记录事件或终态写进物理状态。构建版本不支持时明确拒绝。
- Test-Current.ps1 -Run rep002-a0，Debug/Release 59/59。中心记录重算结果相同；改冲量/终点/构建版本则失败，原输出不变；真实 CLI 22 球开局 record.shot 在独立进程中重放通过。
- 当前范围：本机同求解器构建的确定性重放；未宣称跨平台一致。未来增加的高低杆/库边/袋口基线须继续纳入重放测试。旧 v1 不具备完整参数，不冒充可重放 v2。

### VAL-005 验收（2026-11-18）

- follow/draw 两组固定基线使用相同球桌和球杆，杆速 0.6 m/s，只改变 Z 打点 ±0.5r。目标球相距 0.075 m；高杆首次接触第 11 步后母球正向跟进，低杆第 13 步后母球出现负向速度，独立 Node 断言不是只看终点。
- 高杆移动中滑滚转换第 5 步，停止第 902 步/3.7583333333333333 s；低杆转换第 24 步，停止第 736 步/3.0666666666666664 s。CSV 每步包含全部速度/角速度，最终均严格零速度且睡眠。
- 两组 CSV 约 204 KB/165 KB，均小于 1 MiB，附初始快照、输入、完整物理记录。Test-Current.ps1 -Run val005-a0，Debug/Release 61/61，包含逐字段基线比较和独立物理重放。参数仍是工程样例。

### VAL-006 验收（2026-11-18）

- 左右塞杆速 0.4 m/s、Y 偏移 ±0.2r，初始球位在对称位置，经真实库边冲量产生非零横向速度。极向量反射 Y，轴向量反射 X/Z；2587 个逐步样本的镜像误差不超过 1e-9。
- 两组均第 2586 步/10.775 s 停止，轨迹约 351 KB/353 KB。Test-Current.ps1 -Run val006-a0，Debug/Release 62/62，含独立物理重放、逐步固定基线和镜像断言，不允许两组都无偏移来蒙混过关。

### VAL-007 验收（2026-11-18）

- 一库、两库、贴库分别建立完整记录和 CSV；旋转碰库复用 left 基线。每组按 30/60/120/144 FPS 重算，完整事件与终态逐字节相同，另做逐步容差 1e-9 基线和独立重放。贴库首次响应时间要求 ≤1e-12 s。
- 一库停止第 361 步、贴库第 557 步、两库第 3725 步且至少两次真实碰库；CSV 分别约 61/99/536 KB，均小于 1 MiB。首次两库夹具路线太长只碰一库，保留失败后改为右上区域两库路线，不降低事件数要求。
- 两库重试 1 发现斜面/袋边同时接触误报 stale pocket response contact，故障保留 build/two-rail-r1-generated/fault.txt。原因是响应重查任意最早接触替换了原片元；改为按原 Primitive 重验，保持点/法线/特征/穿透校验，伪造片元号仍拒绝。把故障步 206 检查点加入服务回归，不以改路线掩盖问题。
- Test-Current.ps1 -Run val007-final，最新相同源码 Debug/Release 66/66，全部 exit 0。既有全部基线未重生成且保持通过；val007-a2 构建期间补过测试，只作为中间证据。

### VAL-008 验收（2026-11-18）

- data/baselines/pocket 固定五组单球袋口实验输入、最终快照和完整事件。entry/capture 均恰好一次 Potted；jaw/mouth-stop/recovery 均零 Potted，jaw 按恢复系数验证真实反弹，recovery 恰好一次回台，停口保持静止无事件。
- 每组在一半步数处序列化再恢复，逐步快照和后续事件与连续运行逐字节相同；全套文件约 116 KB。正入实验经历多次斜面弹跳，只有袋底捕获才记落袋，不按入口触发计分。
- Test-Current.ps1 -Run val008-a0，Debug/Release 67/67，全部 exit 0。本任务是独立袋口核心实验，不冒充 UI/规则计分/实测校准；统一服务的 22 球进袋已在 PHY-021 验收。

### COR-006 多球查看器验收（2026-11-18）

- tools/shot-viewer.html 直接本地打开，读取 result.json+trajectory.csv，显示真实多球、轨迹、库/袋几何、接触点、事件列表、按事件跳转、步进、播放和调试开关；旧 trajectory.html 保留单球功能并链接新入口。所有文本用 textContent，不执行外部文件脚本。
- Chrome 原生 CDP 自动检查真实 22 球 10602 帧、13 事件加载，首次碰撞跳转、末步/前后步/播放，桌面 1280x800 和手机 390x844 无横向溢出；采样 1116 种画布颜色，无 JS 异常。证据 build-evidence/shot-viewer-1795001048505/{desktop.png,mobile.png,result.json}，截图已检查。
- Test-Current.ps1 -Run cor006-a0，Debug/Release 67/67；独立 Node 检查多球解析和坏数据拒绝。浏览器采用已有本机 Chrome/CDP，不宣称使用了未安装的 Playwright，也不需要下载在线资源。

### REP-003 验收（2026-11-18）

- ReplayController 先实际重算并校验记录，每 120 步保留求解器检查点，跳转至最近前置检查点后重算，不保存所有步/所有球的全量常驻缓存。SeekStep/SeekTime/SeekEvent/SeekFault 提供只读快照，时间定位为首个不早于目标时间的完成物理步。
- 测试逐个步号与连续模拟序列化快照一致、逆序事件跳转、首个真实碰撞、首个真实落袋，以及超时故障的真实故障前检查点。非法步/事件/NaN 时间或坏记录不会改变当前状态。
- Test-Current.ps1 -Run rep003-a0，Debug/Release 68/68，全部 exit 0。阶段 2 的 11 项已完成；准备干净副本验证和阶段推送。完成数 43/121（REVIEW=10，BLOCKED=2，TODO=66）。

### RUL-002 验收（2026-11-18）

- ShotPhysicsResult/BuildShotRuleInput 显式接收 BallDefinition，核对 ID/球类型/半径/质量/材质；不从 ID 或 Actor 猜球类型。只读投影物理事件得到母球首次碰球、顺序落袋列表和母球落袋标记，检查事件游标、状态转移和最终静止。
- 真实高杆碰撞记录、真实服务进红球验证；重复元数据、无母球、篡改 FirstContact/Potted 缓存、错误事件序号等拒绝，失败不修改输出。故障模拟不得计分。源码扫描无 Unreal 头文件。
- Test-Current.ps1 -Run rul002-a0，Debug/Release 69/69，全部 exit 0。它只提供规则输入，不提前宣称犯规/计分/回合已完成。

### RUL-005 验收（2026-11-19）

- MatchState 升级为 v2，增加 NominationPending、FreeBallNominated、FreeBallType、RespottedBlack；v1 文本可读取并迁移。ColorAfterRed 必须先 NominateColor，红阶段正常红球得 1 分并转入待点名彩，末红后彩球按分值计分并生成复位列表。
- EvaluateShot 只处理正常路径：要求物理事件输入已校验、首次接触等于 Ball On、母球未落袋、无犯规/FreeBall/最终彩球未实现状态；分数溢出、错误点名、错误阶段和状态输入事务性拒绝。
- rules_scoring 既有显式事件测试，也用真实服务生成的碰球/落袋记录检查红球加分。首轮失败仅为连续彩球夹具在进入 FinalColors 后仍使用红后彩路径；修正为每个彩球独立的 ColorAfterRed 状态后，Test-Current.ps1 -Run rul005-a1 Debug/Release 70/70 全部通过。

### RUL-006 验收（2026-11-19）

- EvaluateCueBallPotted 从 ShotPhysicsResult 只读生成 Foul/CueBallInHand/SuppressObjectScoring 和同杆目标球列表，不计算 RUL-008 罚分，也不把母球当目标球得分。输入必须是真实一致的 Potted 事件/终态；缓存矛盾被拒绝。
- PlaceCueBallInD 使用 TableDefinition 和显式 DLineX=-1.04、DCenterY=0、DRadius=0.292；检查半径高度、布面边界、D 区和与已占球的重叠。目标类型错误、越界和重叠均拒绝。
- Test-Current.ps1 -Run rul006-a2，Debug/Release 71/71。a0/a1 的失败是测试夹具把母球 Potted 列表顺序/缓存标记写矛盾，修正为真实事件顺序后通过；实现没有放宽物理或规则校验。

### RUL-007 验收（2026-11-19）

- FirstContactResult/EvaluateFirstContact 只读取 ShotPhysicsResult 和 MatchState：首次 BallBall 事件涉及母球时取另一球，按显式 BallDefinition 与当前 BallOn 匹配；无首次接触为 NoContact，类型不匹配为 WrongBall，二者均标为犯规候选。
- 测试覆盖红阶段合法/错误/未接触、ColorAfterRed 彩球、未知球引用、进行中和 Finished 状态拒绝，失败不改变已有结果。该任务不计算罚分、不切换回合。
- Test-Current.ps1 -Run rul007-a1，Debug/Release 72/72。a0 仅为测试错误使用不存在的 ShotPhysicsResult::Serialize，修正为保存结果字段后通过。

### RUL-008 验收（2026-11-19）

- FoulValueResult/CalculateFoulValue 输出原因、罚分、对手玩家和相关最高球分值。罚分为 `max(4, relevant value)`，相关值来自错误首次接触、母球落袋或非法目标球进袋；合法正常杆返回无犯规/零字段。
- 覆盖无首次接触最低 4、错碰黑球 7、母球进袋最低 4、对手归属、Free Ball 尚未实现时明确拒绝、非法事件缓存和状态校验。RUL-008 不修改 MatchState，不实现回合切换或 Miss。
- rul008-a0/a1/a2 的失败均是测试夹具：母球定义重复、未接触事件游标未同步、事件时间越过终态；最终将夹具改为合法事件序列后 `rul008-final` Debug/Release 73/73 全部通过。

### RUL-009 验收（2026-11-19）

- MultiBallShotResult 保留物理 `PottedOrder`，按阶段和 Ball On 分类 `ScoringBalls`/`IllegalBalls`；多红在红阶段可正常计分，红夹彩、红后多彩、错碰和母球进袋均抑制正常计分并标记犯规原因。
- 测试覆盖同杆多球的合法、混合非法、多个彩球、母球与目标球同时进袋、错误首次接触，且验证事件时序、终态袋口状态和无引擎依赖。RUL-009 不修改比分/回合，RUL-010 负责回合切换。
- rul009-a0 编译夹具失败（CHECK 宏解析 vector initializer 逗号）；a1 修复宏夹具后发现母球事件时间早于目标球；rul009-final 修正为合法时序后 Debug/Release 74/74 全部通过。

### RUL-010 验收（2026-11-19）

- ApplyTurnResult 对已完成的杆结果做单一职责回合更新：合法得分且 ContinueBreak 保持当前球员；合法未进球、犯规均切换；母球进袋把下一杆设为 CueBallInHand。ShotInProgress 清除。
- 提供底层 TurnInput 及 ShotScoreResult+MultiBallShotResult 组合入口，检查玩家索引/状态一致；空犯规原因、未完成杆和不一致规则结果事务性拒绝。Free Ball/Miss 旗标由后续任务设置，不在此猜测。
- Test-Current.ps1 -Run rul010-a0，Debug/Release 75/75，全部 exit 0。

### RUL-011 验收（2026-11-19）

- FindColorRespot 优先回本点；本点占用时按黑、粉、蓝、棕、绿、黄寻找最高分空点，返回 OwnSpot/AlternateSpot/NoSpotAvailable，不移动占位球。多彩球按高分到低分、同分 ID 顺序确定性处理并更新局部占位。
- 测试覆盖本点、蓝球本点占用后回黑点、六点全占用、黑蓝同时复位、非法颜色/重复占位和事务性输出。替代点仅限现有显式球点；全占用返回可处理结果，不猜测沿纵向最近空位。
- Test-Current.ps1 -Run rul011-a0，Debug/Release 76/76，全部 exit 0。实际放置到物理快照/规则替代点延伸由调用层处理。

### RUL-012 验收（2026-11-19）

- EvaluateFinalColor 仅用于 RemainingReds=0/FinalColors，按黄绿棕蓝粉黑推进。合法进球加对应分值、彩球永久移除且不复位；最后黑球后进入 Finished。错碰、未进、母球进袋和非法多球进袋返回明确非法结果供 RUL-008/010 组合。
- 测试覆盖完整黄到黑 27 分顺序、每次 BallOn 推进、最终 Finished、错序和未进；分数溢出/非法阶段事务性拒绝。该任务不决定平分重摆黑，留给 RUL-015。
- Test-Current.ps1 -Run rul012-a0，Debug/Release 77/77，全部 exit 0。

### REP-004 验收（2026-11-19）

- FrameSave/snooker-frame-v1 保存游戏版本、完整 PhysicsBundle、MatchState v2、当前 PhysicsSnapshot v3、显式球定义和完整 shot-v2 历史；检查参数版本、球集合/物性、唯一母球、历史参数一致和资源上限。
- snooker_frame --continue 从已静止存档规范化新杆 BeforeShot，运行统一服务，追加记录并原子输出新存档。CTest 先建非默认比分/当前球员存档，再用两个独立进程各继续一杆，最终与单进程连续两杆逐字节一致；关闭/重启不丢 MatchState。
- 首次专项 CMake 脚本单行 if 语法失败；重试 1 发现第二杆初始阶段仍为 AfterShot；规范化为 BeforeShot 后专项通过。Test-Current.ps1 -Run rep004-final，Debug/Release 78/78，全部 exit 0。存档迁移仍属 REP-005。

### RUL-015 验收（2026-11-19）

- ResolveFrameEnd：Finished 且分数不等给出 Winner；平分时按调用方显式 starter 进入 FinalColors/Black/RespottedBlack；重摆黑球后产生分差则 Finished。状态旗标清理并保持事务性。
- StartNextFrame 要求已完成且非平分，复用 CreateFrameOpening，frame 编号加一，显式 Breaker，比分/旗标/球位归零；旧 frame 状态不修改，可由 FrameSave 历史回放。
- Test-Current.ps1 -Run rul015-a0，Debug/Release 79/79，全部 exit 0。抽签/开球方由调用方传入，核心不使用随机数。

### RUL-013 验收（2026-11-19）

- QuerySnookered 对每个 active Ball On 检查左右极限擦边路径，只考虑球体遮挡；所有目标两侧均被遮挡才是 Snookered。单侧遮挡不成立。Offer/Nominate 更新 MatchState v2 的 FreeBallAvailable/FreeBallNominated/FreeBallType。
- 点名球首次接触合法时按 Ball On 分值计分；点名球进袋进入复位列表。未进袋时若仅由点名球造成对手斯诺克则犯规；FinalColors 粉球在台、仅粉黑特例允许。错误首次接触/非法进球/母球进袋明确犯规。
- 首次专项卡死来自测试夹具给 Balls 追加黑球却漏增 PocketStates，越界写导致 Windows 崩溃等待；修正成配对状态并干净重建。Test-Current.ps1 -Run rul013-final，Debug/Release 80/80，全部 exit 0。遮挡模型只算球，不算库角，按计划限制。

### RUL-014 验收（2026-11-19）

- snooker-rules-v1 新增 match/practice 参数文件（Miss 开关、最低罚分、D 线/半径），解析使用经典区域和资源边界。比赛模式只有犯规首次接触、击球前至少一个目标左右完整路径都清晰、且击球方无需斯诺克追分时 Miss；练习模式不判。
- MissPending 结果支持 PlayFromCurrent（下一位从当前球位）或 RestoreAndReplay（恢复击球前快照，由犯规方重打），清除待处理旗标且不修改输入快照。未实现三次 Miss 判负，按计划排除。
- Test-Current.ps1 -Run rul014-a0，Debug/Release 81/81，全部 exit 0。可视遮挡只计算球体，不计算库角；比分可用分值按红/彩阶段上限保守计算。

### REP-005 验收（2026-11-19）

- MigrationReport 提供 Current/Migrated/RecognizedIncompatible/UnsupportedFuture/Invalid。MatchState v1 迁移到 v2 默认新旗标；PhysicsSnapshot v2 迁移到 v3 默认全 OnCloth、EventCount=0。
- legacy shot-v1 仅识别并明确报告“缺完整 PhysicsBundle，不能物理重放”，不伪造参数；shot-v2/frame-v1 可检查当前格式。未知未来 match/snapshot/shot/frame 版本明确拒绝。
- snooker_migrate 提供命令行入口。Test-Current.ps1 -Run rep005-a0，Debug/Release 82/82，全部 exit 0。迁移失败不改变目标，Match/快照兼容样例来自实际旧格式文件。

### REL-004 验收（2026-11-19）

- snooker_fault_package 输出 fault.txt、checkpoint.snapshot、physics.bundle、shot.input、fault.log、README.txt、manifest.txt；输出目录必须为空，所有文本二进制/LF 写入。fault-v2 保留有效检查点和参数包，输入用于杆级诊断。
- CTest 在 core_physics_fault 生成真实 VelocityExplosion 后打包，逐字节比较 fault.txt，仅以包内文件为工作目录运行 snooker_fault_replay，要求同码同步复现；日志必须含 code/step。
- rel004-a0 仅因工具遗漏直接 ShotInput 头编译失败；补头后 Test-Current.ps1 -Run rel004-a1 Debug/Release 83/83 全部通过。REL-004 是可复现故障包，不替代系统崩溃转储/UE Crash Reporter。

### REL-002 验收（2026-11-19）

- snooker_stability 使用固定种子交替固定中心杆/随机合法方向力度，每第 10 杆加入靠库入射，逐杆新建公共服务、运行到静止、检查 Fault=None，并汇总 FNV 结果哈希、耗时、工作集、最大步数/事件。
- CTest stability_50：Debug 50 杆约 15.2 s、Release 约 1.28 s，均 0 故障、内存增长 0、相同 hash=11203345963539698158、最大 1098 步/4 事件。Test-Current.ps1 -Run rel002-final，双配置 84/84。
- 计划要求的 Release 2000 杆：70.734 s，0 故障、无卡死/异常，内存从 4,202,496 到 5,050,368，增长 847,872 字节 <10 MiB，最大 1286 步/4 事件，hash=17146014793590329516；报告 build-evidence/stability-2000-release.json。
- rel002-a0 编译失败（Windows max 宏/混合 auto）；a1 证据目录复用未执行；a2 模拟成功但 CMake 正则转义错误；改用 string(JSON) 后 final 通过。未放宽稳定性阈值。

### REL-006 验收（2026-11-19）

- NETWORK_SYNC_DESIGN.md 定义按杆服务器权威协议：握手比较游戏/求解器/PhysicsBundle/RulesProfile/快照/事件/存档版本；ShotStart 同步预杆快照+输入；客户端本地重算但不提交比分/球位。
- 每杆结束比较规范事件/终态哈希；首差异停止规则提交，重新核对版本并请求完整 MatchState、球定义、shot record 和整份后快照。禁止局部球位补丁，恢复失败或版本/hash 仍不一致则断线。
- 预测仅用于瞄准/动画/可选球运动，回滚粒度一杆，恢复预杆快照并重演权威输入。资源/认证/重放攻击和故障包策略已写明；这是设计文档，不声称网络传输已实现。
- network_sync_design CTest 检查关键协议约束。初始专项仅因检查短语大小写/措辞不匹配两次失败，修正测试契约后通过；Test-Current.ps1 -Run rel006-final Debug/Release 85/85 全部通过。

### 阶段 3/整轮收敛记录（2026-11-19）

- 阶段 3 已完成：RUL-002、RUL-005、RUL-006、RUL-007、RUL-008、RUL-009、RUL-010、RUL-011、RUL-012、RUL-013、RUL-014、RUL-015、REP-004、REP-005、REL-002、REL-004、REL-006、AIC-001、AIC-002、AIC-003、AIC-004、AIC-005，共 22 个本轮可推进任务；阶段 2 的 11 项已在此前完成。
- 最终独立副本：Verify-Standalone.ps1 -Run stage3-n19，configure、Debug build/test、Release build/test 全部 exit 0，双配置 90/90；工作区没有 UE5，也没有提交 build/build-evidence。
- 唯一任务状态统计：DONE 65/121、REVIEW 10、BLOCKED 2（FND-002/FND-003，缺 UE5）、TODO 44。REVIEW 主要是已完成独立部分但等待 UE DataAsset/插件/编辑器验收的任务；没有把 UE 任务伪标为 DONE。
- 当前 36 项计划已经完成。后续若继续，优先处理规则扩展/规则回归或 REL-001 性能采样；UE 相关任务仍需 Unreal Engine 5.8.4 环境。

### AIC-001 验收（2026-11-19）

- 新增独立 AICore 静态库。IAIStateQuery 只读暴露 MatchState、PhysicsSnapshot、BallDefinition、CueProfile、BallOnQuery 和按 ID 球状态；不提供修改接口，AI 状态由构建时拷贝拥有。
- 查询构建检查唯一母球、ID/物性匹配和合法 Ball On，生成包含规则/物理/球杆/定义的稳定 FNV 哈希。构建前后原始 Match/Physics 序列化字节不变；相同输入哈希相同，物性不一致拒绝。
- Test-Current.ps1 -Run aic001-a0，Debug/Release 86/86，全部 exit 0。未接入 UE、未直接修改球状态。

### AIC-002 验收（2026-11-19）

- ShotCandidate 保存母球/目标球/袋口、单位出杆方向、Ghost Ball 球心、打点/偏移、速度、切角和风险。CreatePotCandidate 从目标到袋口反推接触球心，再从母球计算方向，只允许当前 Ball On。
- ToShotInput 使用查询中的同一 CueProfile，设置相同 CueBallId/ProfileId/打点/速度并调用 ShotInput::ValidateFor；AI 不使用隐藏输入或直接改球。非法目标、袋口、负速度、退化方向事务性拒绝，查询哈希不变。
- aic002-a0/a1 是直接头依赖遗漏（ShotInput、PhysicsBundle 别名）；补显式头后 Test-Current.ps1 -Run aic002-a2 Debug/Release 87/87 全部通过。

### AIC-003 验收（2026-11-19）

- EvaluateCandidate 将 ShotCandidate 转为玩家同构 ShotInput，通过 CreatePhysicsService/BeginShot/Step 实际计算到静止，生成完整 PhysicsShotRecord；统计合法/总落袋、母球落袋、风险和解释性得分。
- 每次评估调用 ReplayShot，要求完整记录逐字节一致；参数版本不符、物理故障或未静止失败且不覆盖原输出。评估前后 IAIStateQuery 哈希不变。
- Test-Current.ps1 -Run aic003-a0，Debug/Release 88/88，全部 exit 0。测试使用真实两球靠中袋局面，不读取保存轨迹驱动物理。

### AIC-004 验收（2026-11-19）

- ChooseBasicScoringShot 枚举所有 active 合法 Ball On × 6 袋 × 0.6/1.0/1.4 m/s，共 18 候选；每个候选走 AIC-003 实际服务与重放，按合法落袋收益、母球/非法落袋惩罚和风险排序，固定 ID/袋口/速度决胜。
- 简单母球-红球-中袋直线局面必须选择 Target=2，得到 LegalPotted>0、CueBallPotted=false、正得分，转换后的普通 ShotInput 通过相同球杆限制并可重放；查询哈希不变。
- Test-Current.ps1 -Run aic004-a0，Debug/Release 89/89，全部 exit 0。AI 只输出候选/输入，不直接修改比分或球位。

### AIC-005 验收（2026-11-19）

- DifficultyProfile 提供 Easy/Medium/Hard：固定种子方向误差、进攻落袋、终态母球安全距离和候选风险权重。每项 WeightedAIResult 输出 offense/safety/risk/error/total 明细；零误差 Hard 不构造零标准差分布。
- 难度测试使用 3 袋×2 速度共 6 个真实 AIC-003 评估，Easy 与 Hard 必须选择不同索引，Hard 合法落袋数不低于 Easy；相同种子 Easy 重复选择和明细完全一致，Hard 记录经 REP-002 精确重放。
- 初版 18 候选 Debug 太慢，缩为代表性 6 候选；完整 18 候选枚举仍由 AIC-004 验收。Hard 零标准差最初触发 Debug 断言等待，改为零误差不采样。Test-Current.ps1 -Run aic005-final Debug/Release 90/90 全部通过。
- 用户反馈 `snooker_test_weighted_ai.exe` 的 Microsoft Visual C++ Debug Assertion：`normal_distribution` invalid sigma。根因是 Hard 的 `ErrorRadians=0` 仍构造了零标准差正态分布；现改为 `ErrorRadians>0` 才创建/采样分布，Hard 直接使用零误差。清理重建专项通过，aic005-popup-fix-final Debug/Release 90/90；截图中的旧 Debug 二进制需重新构建后才包含修复。
- 目标完成数已达到 65/121；剩余 REVIEW=10、BLOCKED=2（UE）、TODO=44。后续 UE 未安装时仍可选择推进部分任务，但不在本轮 36 项承诺范围。
### 独立核心任务补充验收（2026-11-19）

本轮在未安装 UE5 的条件下推进以下五项任务。独立部分均已实现并有 CTest/Node 验证；含 UE5 的原始验收范围不被虚报为完成。

| 任务 | 独立交付 | 当前状态 |
|---|---|---|
| FND-008 | `DebugOptions`、`--debug=`、`debug.json`，支持 trajectory、collision-points、contact-normals、sleeping、physics-steps、all、none | REVIEW：UE Developer Settings/Console Variable/3D 绘制待 UE5 |
| VAL-001 | `snooker_physics_lab`，生成 single-ball、ball-collision、cushion、pocket 四类场景快照和输入 | REVIEW：UE `Map_PhysicsLab` 待 UE5 |
| VAL-002 | 2D 查看器增加 Top/World 投影、速度/角速度向量、接触法线、睡眠状态和时间轴信息 | REVIEW：UE 调试绘制组件和 3D 世界视图待 UE5 |
| VAL-010 | `MEASUREMENT_RECORD_TEMPLATE.md` 和 `measurement-record.template.csv`，每条记录强制关联 PhysicsBundle 版本 | DONE |
| REL-001 | `GetPerformanceSamples()`、`snooker_performance`、逐步/整杆/搜索/碰撞类型耗时 CSV 和摘要报告 | REVIEW：Unreal Insights/目标硬件采样待 UE5 |

验证：`Test-Current.ps1 -Run core-five-final3` 的 configure、Debug build/test、Release build/test 均 exit 0，Debug/Release 各 94/94；`physics_lab_scenarios` 会真实运行四个预设并分别校验 BallSettled、BallBall、Cushion、MouthEntered/PocketContact/Potted 事件。性能测试使用真实两球碰撞，要求 `ball_ball_time_ns` 和 BallBall 次数非零。真实 `snooker_simulate --debug=...` 生成 `debug.json` 通过。Chrome/CDP 使用真实 22 球数据验证 Top/World 切换、速度/角速度/法线/睡眠叠加、事件跳转、步进、播放和桌面/手机布局，1172 种采样颜色且无 JavaScript 异常。

按唯一任务状态重新统计：DONE 66/121、REVIEW 14、BLOCKED 2、TODO 39。`FND-002`、`FND-003` 仍因 UE5 环境保持 BLOCKED。

### 独立核心健康检查（2026-11-20）

- 当前工作区与 `origin/main` 同步且干净；任务书 121 项与状态表 82 项已标记任务一一对应，未标记的 39 项全部属于 UE5/目标硬件依赖范围。
- `Test-Current.ps1 -Run health-final-20261120`：配置、Debug 构建/测试、Release 构建/测试全部 exit 0；Debug/Release 各 94/94。
- `Verify-Standalone.ps1 -Run health-clean-20261120`：干净源副本 Debug/Release 各 94/94，确认构建不依赖本地既有二进制。
- 独立核心目录无 Unreal 头文件依赖；Node/JavaScript 语法检查 15/15 通过；Chrome/CDP 多球查看器验证通过。
- 严格 MSVC `/W4` 核心库构建通过且无告警；补充启用 `/EHsc`，修复快照恢复参数遮蔽和 frame end 有符号/无符号比较告警。
- 故障通道约定：`Fault` 不作为 `PhysicsEventKind` 事件追加；物理故障通过 `PhysicsRunState::Faulted`、`PhysicsFault`、`GetFault()` 和故障包独立传递。

### COR-004 状态收尾验收（2026-12-01）

- 对照原始任务核实七类参数、schema、默认样例及版本字段，并追踪共享 PhysicsBundle 解析器、CLI 文件重读和真实 UE Subsystem 配置入口。COR-010 已完成同文件参数读取的 UE 验收，COR-004 更新为 DONE，原始验收剩余 0。逐项映射见 [验收摘要](sessions/2026-12-01-cor-004-checkpoint.md)。
- 复用 [COR-010 既有证据](evidence/cor010-20261201.md) 第 5/6 项及其 Debug/Release 96/96 记录。本次只读复核两配置四场景的完整参数文本、真实 Automation 报告和相关 CTest 记录，完成 UTF-8、相对引用、格式及状态一致性检查。
- 按主表与任务书 121 个唯一任务重新统计为 DONE 77/121、REVIEW 9、TODO 35、IN_PROGRESS/BLOCKED 0。下一候选为 DAT-001 的 UBallDefinitionAsset，本次停在 COR-004 收尾。
