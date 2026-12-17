Use `Map_` for maps. `Map_FoundationExample.umap` contains the FND-003 static cube used to verify saved mesh and material references.

## Map_PhysicsLab

Open `/Game/Snooker/Maps/Map_PhysicsLab` in the UE5.8.4 Editor and select **Play**. The overhead camera shows the six-pocket table, and the single-ball shot starts automatically. Use the in-game developer console to start or restart a preset on the same table.

| Console command | What to look for |
|---|---|
| `Snooker.Lab.Preset single-ball` | The cue ball rolls to a stop on the cloth. |
| `Snooker.Lab.Preset ball-collision` | The cue ball strikes the red object ball. |
| `Snooker.Lab.Preset cushion` | The cue ball rebounds from the end cushion. |
| `Snooker.Lab.Preset pocket` | The cue ball enters the middle pocket and disappears when the core reports it potted. |

The map stores the bundle, initial snapshots and shot inputs generated for the standalone lab. See the [map authoring script](../../../../tools/ue/create_physics_lab.py) and [verification evidence](../../../../docs/evidence/val001-20261210.md).

### Walk around the table

In Development or DebugGame, start Play in `Map_PhysicsLab` and enter `Snooker.Lab.Walk` in the console. Close the console and focus the game viewport. You start one metre from the short rail. Use the mouse to look around and **W A S D** to walk relative to the direction you face. Looking up or down keeps your feet on the same level. Hold two keys to move diagonally or slide along a rail. Enter `Snooker.Lab.Walk` again to restore the overhead camera.

Hold **C** to crouch. Your eye level drops from 162.5 cm to 107.5 cm above the floor and your top speed drops from 180 to 90 cm/s. Release **C** to stand. If something blocks your head, move out from under it to stand automatically.

Walking uses a 32 cm radius capsule on a flat plane. The lab supplies a player blocker that matches the table footprint. Other obstacles must have collision enabled for queries and block the Pawn channel. The lab has no outer walls. The walking controls do not change the running shot.

### Switch the walking view

Start in [walk mode](#walk-around-the-table) at eye height facing the middle of the cloth. Press **V** to pull the camera back up to 150 cm for a wider view. Press **V** again to return to eye height. You can turn all the way around and look from 75° down to 25° up. Hold **C** for a lower angle in either view. A [locked target](#lock-the-walking-camera) stays centered during the switch.

The camera moves closer immediately if the table or a wall gets between it and your eyes. It moves back out over at most 0.3 seconds once clear. To add a wall to the lab, enable query collision and block both **Pawn** and **Camera**. If a wall is between you and the table, walk around it to restore the sight line.

### Lock the walking camera

In Development or DebugGame, run `Snooker.Lab.Preset ball-collision` to show both balls. Enter [walk mode](#walk-around-the-table), close the console and use the number row.

| Key | Target |
|---|---|
| **1** | Cue ball |
| **2** | Visible object ball |
| **3** | Pocket center |
| **4** | Center of a straight cushion face |
| **Q** | Release the target and resume mouse look |

Press the same number again to cycle through that group. While locked, the camera follows the displayed target as you walk or crouch. Selecting an empty group keeps the current view. A ball lock ends when the ball is potted or a new preset replaces it. Choosing a target neither pauses nor restarts the shot.

### Approach the shot

In [walk mode](#walk-around-the-table), run `Snooker.Lab.Preset ball-collision` and wait for both balls to stop. Press **2** to center the red ball. With both balls in view, press **E**. The camera moves from your current eye or wide view to a position above and behind the white ball, looking along the line to the red. Your feet stay in place.

Press **Q** during the move or at the aiming view to travel back to your red ball lock. Press **Q** again once back to resume free look. This previews the stance without confirming it or taking a shot. If the path is blocked or a ball would leave the frame, the camera stays in observation. Try **V** for a wider starting view or walk to another angle.

### Inspect a shot

In Development or DebugGame, run `Snooker.Lab.Preset ball-collision` and let the balls settle. Enter `Snooker.Lab.View timeline` to see the frame range. Use `Snooker.Lab.Frame 10` to inspect sample 10, or choose another index within that range. Switch views to examine the same instant from different angles.

| Console command | Display |
|---|---|
| `Snooker.Lab.View world` | Oblique perspective of the 3D table. |
| `Snooker.Lab.View top` | The map's overhead orthographic projection. |
| `Snooker.Lab.View timeline` | Overhead view with a time bar, red contact ticks, a white cursor, frame range, physics step and seconds. |
| `Snooker.Lab.Frame live` | Follow the latest snapshot, including the final positions after rest. |
| `Snooker.Lab.View off` | Hide trajectory diagnostics and return to the live overhead view. This is the default. |

Cyan lines trace each ball up to the selected frame. White arrows show linear velocity (0.30 seconds of travel) and orange arrows show angular velocity (1.5 cm per rad/s). Red markers locate ball, cushion, jaw and pocket contacts. The timeline marks every contact recorded so far, including those after the cursor.

Frame 0 is the post-strike snapshot. Each subsequent sample captures a new physics step observed by the lab on a render tick. Several fixed steps can pass between samples. The time bar uses simulation seconds. Seeking changes only the display while the service continues the shot. Starting a preset replaces the recording and resumes live tracking in the selected view.
