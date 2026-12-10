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
