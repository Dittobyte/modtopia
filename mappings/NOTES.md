# Evidence for the mappings

Each entry, and how it was identified. Found in our own dumps of the game, by reading its code with a disassembler (Pokopia Native's nxlift
`--dis`) and checking the effect in the running game.

## 2.0.1 (main 76a489f3...)

| Name | At | Evidence |
|---|---|---|
| `Camera::BuildProjection` | main+0x1f12114 | Builds a camera's projection from +0x148 (vertical field of view, radians: halved, then its tangent), +0x14c (aspect), +0x140 / +0x144 (near, far). Pokopia Native's wide view changes +0x14c here; the field-of-view example scales +0x148's value and the view widens |
| `Ui::WorldToScreen` | main+0x10fc06c | Maps a world point (x0's view, w2's index) to 1920x1080 pixels at x1; the markers over objects follow it (Pokopia Native's wide view, docs/wide-view.md) |
| `GameMgr::IsOnline` | main+0x207b0 | Loads the `GameMgr` pointer, returns bit 0 of +0x90; Link Play's checks call it (Pokopia Native's Story co-op) |
| `Story::Update` | main+0xba660 | Runs while GameMgr+0x8c bit 0 (the story system) is set, with the frame's time in s0; once a frame in the world |
| `LinkPlay::BuildPermissionMask` | main+0xb0f60 | Builds the session's permission mask at GameMgr+0x8c whenever a session starts or the town changes (Pokopia Native's Interact everywhere) |
| `GameMgr` | main+0x3561710 | The pointer the four functions above load |
| `GameMgr.stage` | +0x18 (1 byte) | The settings screens compare it with 12 (Palette Town) and with stage type 1 (stages 1-10, the story towns) |
| `Camera::LookAt` | main+0x1f12368 | Copies eye (x1), target (x2) and up (x3), 16 bytes each, to camera +0x10 / +0x20 / +0x30 and its float arguments to +0x148 (fov), +0x140 / +0x144 (near, far), +0x14c (aspect), then calls the view-matrix builder at +0x6c and `Camera::BuildProjection`. 15 callers. In the world it runs about 45 times a frame on short-lived cameras (through main+0x11061bc) whose values do not decide the picture: changing them there moves nothing on screen |
| `Camera::Update` | main+0x1f11e78 | Rebuilds a camera's view (the call at +0x30) and projection when its flags at +0x160 / +0x161 say so, then the view-projection. 40 callers. In the world, once a frame each: the game's own camera (called from main+0x8cc570), the engine's copy (from main+0x22bba00, the picture follows it), one more copy, and the UI's camera |
| `Clock::SetNow` | main+0x1129004 | Calls the function that asks the SDK for the current time and calendar, then stores year, month, day, hour, minute, second as six s32 at x0. 16 callers, the clock sync among them |
| `TimeMgr::Update` | main+0x1f79b8 | Adds the frame's time (s0) to the float seconds-of-day in the save (SaveRoot + 0x13d363c) each frame, and calls `TimeMgr::Sync` every 10 s |
| `TimeMgr::Sync` | main+0x1f9140 | Reads the real clock through `Clock::SetNow` and moves the game's clock by the difference |
| `Weather::Set` | main+0x1f8604 | Two script-command handlers call it with (EnvMgr + 0x10, id, lock, delay 0, fade -1 or seconds); with no delay it writes the id to SaveRoot + 0x13d3a56 and applies it; lock sets bit 1 of SaveRoot + 0x13d3630. Seen in the game: id 1 is clear, 2 cloudy, 3 rain (it starts after about 6 seconds and is full 10 seconds later, and waters the ground); 4 looked like 1. Where the game has no weather (a flag it checks itself) the call only stores the id |
| `Player::MoveSpeed` | main+0x6d8274 | Reads the stick thresholds from the second tuning table (entries 0xad to 0xb0: 5, 50, 120, 124; doubling 0xaf or 0xb0 stops the player), asks the character by two virtual calls for its walking speed (vtable +0x118) and running speed (+0x110), and blends them by the stick's tilt between the thresholds |
| `Player::SpeedFactor` | main+0x6cab44 | Returns entry 0x63 (mode 0) or 0x65 (mode 1) of the second tuning table (0x86 / 0x88 when the character's +0x5d bit 5 is set) as a float divided by 100; the movement code at main+0x6ca6e0 multiplies its speed by it |
| `Tuning` | main+0x36ca678 | The pointer the function above loads: an object of nine table pointers, filled by the loader at main+0x11297c0 |
| `Message::UpdateSpeed` | main+0xe954c4 | Called every frame for a message being shown: multiplies the language's factor (tuning table 3), the text speed setting's row and the fast-forward factor, and stores the characters per frame at the message +0x200 (`str s0,[x19,#0x200]` at +0x150); the reveal loop at main+0xe95640 adds it to its counter |
| `Item::MaxStack` | main+0x2a7f0c | Returns the u16 at the start of row 0 of a master table (`ldrh w0,[x8]` at +0x70), whatever its argument; the add-to-inventory path (main+0x5b5400) clamps each slot's one-byte count to it, and ten more places read the same row directly |
| `Drops::Roll` | main+0x7971b0 | Rolls a drop table row (four counts, four chances out of 10000, four items) into up to four 16-byte stacks, the count a byte at +0xc; block breaking (main+0x21f748) and nine other callers use it |
| `EnvMgr`, `SaveRoot` | main+0x35616f8, main+0x3561930 | The pointers those functions load |

## 1.0.5 (main 816c5358...)

| Name | At | Evidence |
|---|---|---|
| `Camera::BuildProjection` | main+0x1e225d4 | The same function instruction for instruction (found by its words; one match) |
| `Ui::WorldToScreen` | main+0x100c60c | The same function (found by its words; one match) |
| `GameMgr` | main+0x3451198 | The pointer the 1.0.5 settings refresher reads +0x18 of, as 2.0.1's does |
| `Camera::LookAt` | main+0x1e22828 | The same function (found by its words, 12 before and after; one match); its view-builder call is at +0x6c too |
| `Clock::SetNow` | main+0x1039844 | The same function (found by its words; one match) |

## The save's records (2.0.1)

The save's serializers name each field (a string like `m_craftCount`) right before writing it, with its place in the record. Seen in
the game, against `SaveRoot`:

| Record | Serializer | At |
|---|---|---|
| The player's record | main+0x5ca320 | SaveRoot + 0x108 |
| The story record | main+0x5d7520 | SaveRoot + 0x4a26a0 |
| The play time record | main+0x5d9f68 | SaveRoot + 0x4a5410 |

When the game saves, the serializers run on a copy elsewhere in memory, not on these.

Fields of the player's record, as one early save showed them:

| Field | Offset, size | What it holds |
|---|---|---|
| `m_pokemonDexHistory` | 0x6fa09c, 1024 | a byte of flags a species; bit 0 set for the ones in the Pokedex |
| `m_habitatHistory` | 0x6f889c, 6144 | 12 bytes a habitat; the first byte is 1 or 3 once found |
| `m_itemHistory` | 0x6d6071, 4600 | a byte of flags an item |
| `m_recipeHistory` | 0x6cfce4, 9000 | 6 bytes a recipe: the second 16-bit number is the order it was learned in |
| `m_emoteHistory` | 0x6d83ec, 128 | a byte an emote |
| `m_developmentLevel` | 0x74138c, 32 | a byte a town: its level |
| `m_ConsecutiveLoginDays` | 0x7415d8, 1 | days played in a row |
| `m_saveDate` | 0x7414d4, 4 | year (16 bits), month, day |
| `m_craftCount`, `m_challengePoint` | 0x7415a8, 2; 0x7415a4, 4 | counters (2 and 50 in that save); what resets them is not known |

The story record has `m_trainerLevel` at 0x1d60 (1 in that save).

## 2.0.1: additional mappings

These mappings use existing static and runtime research. Confidence follows the evidence: verified means checked
in code or observed at runtime; likely means a supported interpretation; guess means an unconfirmed inference.
Function entry words were checked against the code image. Existing published names keep their values.
Addresses are main-relative. R is SaveRoot, GM is GameMgr, and PM is PlayerMgr.

### Places inside functions (hook sites)

Addresses inside a function, for a hook with an `offset` into a mapped function (or a `main+` target). The word is the
instruction there, for the hook's `word`.


### Functions: Camera

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Camera::PlaceFollowCamerasAll` | main+0x783c0 | verified | read in the code |
| `Camera::PlaceFollowCamera` | main+0x78440 | verified | large function read in full; guards on the active camera being the embedded follow camera |
| `Camera::PlaceFollowCameraExtra` | main+0x7a010 | likely | called next to 0x78440 for each slot |
| `Camera::StepVerticalTargetOffset` | main+0x7ad30 | verified | reads the five height offsets of the camera tuning block |
| `Camera::FollowBlendFactor` | main+0x7b024 | verified | rate blends follow_cam+0xe4/+0xe8; read in the code |
| `Camera::GetPlayerCameraTarget` | main+0x7b094 | verified | reads the player's virtual and the target source mode byte |
| `Camera::ComputeFollowTarget` | main+0x7b190 | verified | transition timers +0x0c/+0x1c/+0x2c and flag bits read in the code |
| `Camera::LookupDeadzone` | main+0x7b70c | verified | indexes by 0x71cba0 result 0..4, follow_cam+0x120 (4 vs not 4), presets +0x11a/+0x11b |
| `Camera::ApplyTargetDeadzone` | main+0x7bca0 | verified | vertical test uses the already lerped delta, which freezes the target above 60 fps (see notes) |
| `Camera::UpdateCachedTargetDelta` | main+0x7be24 | verified | named in the camera placement table |
| `Camera::BuildUncollidedEye` | main+0x7bef0 | verified | reads follow camera pitch, yaw and distance state |
| `Camera::RecomputePitchYawFromEye` | main+0x7c004 | verified | named in the camera placement table |
| `Camera::AutoRecenterBehindPlayer` | main+0x7c0c0 | verified | uses the idle timer at +0x13c |
| `Camera::CameraDistanceTarget` | main+0x7c96c | verified | pairs with 0x7c9e8 |
| `Camera::CameraWallPushIn` | main+0x7c9e8 | verified | listed together in the placement table |
| `Camera::CameraPitchAutoFollow` | main+0x7cc20 | verified | named in the placement table |
| `Camera::CameraSlopeAlign` | main+0x7d720 | verified | named in the placement table |
| `Camera::CameraWaterSurfaceClamp` | main+0x7dc00 | verified | named in the placement table |
| `Camera::CameraSphereRayCollision` | main+0x7e3e0 | verified | named in the placement table |
| `Camera::SphereOverlapsSolid` | main+0x7e820 | verified | camera placement calls it with flags 0x1180; reads the world via GOT 0x3483b10 |
| `Camera::CameraPostCollisionEaseOut` | main+0x7f240 | verified | step count comes from tuning +0x138 (30) |
| `Camera::CommitFollowCameraResult` | main+0x7fc80 | verified | listed with 0x7f240 as the last steps of placement |
| `Camera::CameraMgrCtor` | main+0x835b4 | verified | read in the code |
| `Camera::ResetCameraForEntry` | main+0x8398c | likely | call from 0xb3378 |
| `Camera::InteractionCount` | main+0x83af0 | verified | 0x83b18 |
| `Camera::CameraViewPass` | main+0x83b40 | verified | read in the camera notes |
| `Camera::FinalViewBlend` | main+0x83d00 | likely | role judged from the call site |
| `Camera::SetCameraMode` | main+0x85050 | verified | read in the code |
| `Camera::CameraMode1Update` | main+0x85810 | verified | no setter found for mode 1 |
| `Camera::InitFollowCamera` | main+0x86fe4 | verified | sole writer of the follow-rate fields and the pitch limits in main |
| `Camera::SyncFollowCameraView` | main+0x87140 | likely | named as the helper of the view write in the camera notes |
| `Camera::UpdateFollowCameraTurn` | main+0x87840 | verified | writes pitch, yaw and the stick flags; read in the camera notes |
| `Camera::WriteFollowCameraView` | main+0x88aac | verified | called through the camera virtual +0x38 during the view pass |
| `Camera::OrbitAngularVelocity` | main+0x410bd4 | likely | read in the code |
| `Player::GetActionCategory` | main+0x71cba0 | likely | result indexes the deadzone table in 0x7b70c and the preview refresh interval |
| `Camera::UpdateViewMatrix` | main+0x10f9270 | verified | called at the end of the follow view write |
| `Camera::UpdateViewMatrixLeaf` | main+0x11013fc | verified | read in the code |

### Globals: Camera

| Name | At | Sure | Evidence |
|---|---|---|---|
| `FollowCameraVtable` | main+0x322cd58 | likely | vtable address from the follow camera constructor |
| `CameraMgrGot` | main+0x3483df8 | verified | image qword read and the camera update |
| `RenderViewRootGot` | main+0x3483e18 | verified | read by the view write and the pointer unprojection |
| `FollowPlacementMgr` | main+0x3561750 | verified | passed on by the camera placement driver to the per-slot placement; not itself a camera |
| `CameraMgr` | main+0x3561948 | verified | read in 0xb80c0 update and 0x78440 guard; live value matched |

### Fields: Camera

| Name | At | Sure | Evidence |
|---|---|---|---|
| `CameraFollow.look_at` | +0x50 (16 bytes) | verified | 0x88aac |
| `CameraFollow.eye` | +0x60 (16 bytes) | verified | 0x88aac copies them to the view; changes with right stick |
| `CameraFollow.pitch` | +0xa0 (4 bytes) | verified | 0x87840, 0x78440 |
| `CameraFollow.yaw` | +0xa4 (4 bytes) | verified | 0x87840, 0x78440 |
| `CameraFollow.follow_rate_a` | +0xe4 (4 bytes) | verified | 0x7b024 read; values 1.0 observed |
| `CameraMgr.active_camera_slots` | +0xc58 (8 bytes) | verified | read by the camera update and the follow placement guard |
| `CameraMgr.mode_per_player` | +0xcc8 (1 bytes) | verified | ctor 0x835b4 and setter 0x85050 |
| `CameraMgr.enabled` | +0xcca (1 bytes) | verified | camera update guard |
| `CameraMgr.screen_mode_index` | +0xccc (2 bytes) | verified | read in 0x2f43ec |
| `FollowCamera.local_slot` | +0x8 (1 bytes) | verified | read by the turn update and the view write |
| `FollowCamera.transition_a` | +0xc (8 bytes) | verified | 0x7b190 interpolates while active and clears the vertical deadzone enable |
| `FollowCamera.transition_b` | +0x1c (8 bytes) | verified | read at 0x7b2f0..0x7b312 |
| `FollowCamera.transition_c` | +0x2c (8 bytes) | verified | read at 0x7b3a4..0x7b358 |
| `FollowCamera.deadzone_blend_timer` | +0x34 (8 bytes) | verified | read at 0x788b0..0x788cc |
| `FollowCamera.look_at` | +0x50 (16 bytes) | verified | written by placement, copied to the render view by the view write |
| `FollowCamera.eye` | +0x60 (16 bytes) | verified | written by placement, copied to the render view by the view write |
| `FollowCamera.pitch` | +0xa0 (4 bytes) | verified | updated from the right stick in 0x87840, read by 0x7bef0 |
| `FollowCamera.yaw` | +0xa4 (4 bytes) | verified | updated from the right stick in 0x87840 |
| `FollowCamera.distance_state` | +0xb0 (16 bytes) | verified | set in init, used by the placement and the distance target |
| `FollowCamera.stick_rates` | +0xcc (8 bytes) | verified | init and turn update |
| `FollowCamera.pitch_limits` | +0xd4 (8 bytes) | verified | written by the init function |
| `FollowCamera.follow_rates` | +0xe4 (8 bytes) | verified | init is the only writer in main |
| `FollowCamera.cached_target_y` | +0xf0 (4 bytes) | verified | 0x7b1a4 and 0x7b29c |
| `FollowCamera.turn_lock` | +0xfe (1 bytes) | verified | 0x87840 and 0x78440 |
| `FollowCamera.manual_stick_active` | +0xff (1 bytes) | verified | 0x87840 and 0x78440 |
| `FollowCamera.deadzone_preset` | +0x11a (2 bytes) | verified | read by 0x7b70c |
| `FollowCamera.distance_preset` | +0x120 (4 bytes) | verified | read by 0x7b70c to choose the deadzone table half |
| `FollowCamera.strafe_twin_angles` | +0x124 (8 bytes) | verified | 0x87840 and 0x88aac |
| `FollowCamera.wall_zoom_recovery` | +0x134 (8 bytes) | verified | 0x78440 (0x7930c) and 0x7f240 |
| `FollowCamera.recenter_idle_timer` | +0x13c (4 bytes) | verified | 0x87840 and 0x7c0c0 |
| `FollowCamera.snap_flag` | +0x148 (1 bytes) | verified | 0x7b024 and 0x7f240 |
| `FollowPlacementSlot.target_source_mode` | +0x90 (1 bytes) | verified | read in 0x7b094 |
| `FollowPlacementSlot.cleared_byte` | +0x91 (1 bytes) | verified | store seen in the placement function |
| `FollowPlacementSlot.deadzone_radii` | +0xa0 (8 bytes) | verified | store at 0x7890c in the placement |
| `FollowPlacementSlot.vertical_target_offset` | +0xb0 (4 bytes) | verified | 0x7ad30 |
| `FollowPlacementSlot.cached_deadzone_preset` | +0xbc (1 bytes) | verified | 0x7b70c |
| `FollowPlacementSlot.placement_flags` | +0xbd (2 bytes) | verified | read by 0x78440 and 0x7b190 |
| `RenderView.eye` | +0x49c0 (16 bytes) | verified | written by 0x88aac |
| `RenderView.look_at` | +0x49d0 (16 bytes) | verified | written by 0x88aac |
| `ViewBlock.eye` | +0x10 (16 bytes) | verified | written by the follow view write |
| `ViewBlock.look_at` | +0x20 (16 bytes) | verified | written by the follow view write |

### Hook sites: Camera

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x7b1f8 | 0xbd400aa5 | `Camera::ComputeFollowTarget` +0x68 | verified | start of transition timer A handling (range 0x7b1f8..0x7b264): interpolates with tuning +0x640/+0x644, clears enable_vdz (timer fields +0x0c/+0x10 of the follow camera) |
| main+0x7b500 | 0xbd4000e1 | `Camera::ComputeFollowTarget` +0x370 | verified | writes out_target = prev_target + alpha * (desired_target - prev_target) (the lerp that feeds the deadzone test in 0x7bca0) |
| main+0x7b608 | 0x3dc00260 | `Camera::ComputeFollowTarget` +0x478 | verified | start of the airborne/landing smooth Y catch-up block (runs when placement flags bit 0x100 is set) (block spans 0x7b608..0x7b6cc) |
| main+0x7b6ac | 0x5fa29062 | `Camera::ComputeFollowTarget` +0x51c | verified | airborne/landing Y catch-up step: the per-frame fraction s3 is applied here with no dt factor (framerate dependent) (fraction = 0.15*(dist/100)*max(dist/100,1), multiplied into the Y delta; caller dt is saved at [sp]) |
| main+0x7bd80 | 0x72a7c988 | `Camera::ApplyTargetDeadzone` +0xe0 | verified | horizontal slow-drift cap: when the action property equals 0x65 the deadzone excess is capped at 0.2 cm per call (not dt scaled) (w5 bit 0 selects this branch) |
| main+0x7bdb0 | 0xbd400426 | `Camera::ApplyTargetDeadzone` +0x110 | verified | vertical deadzone freeze-and-snap region (0x7bdb0..0x7be20): compares lerped \|out.y - prev.y\| to the vertical deadzone, then snaps to desired.y -/+ dz (explains the glide/underwater jitter at high frame rates) |
| main+0x87cd0 | 0xf94002e8 |  | verified | each follow-camera update after the scene gate, before the camera-turn gate; x19 = follow camera (static code reading; existing mid-site used for mouse camera) |
| main+0x87d30 | 0x1e2a1001 | `Camera::UpdateFollowCameraTurn` +0x4f0 | verified | after the right-stick x read in the follow camera update (x19 = follow camera); 0x87cd0 is the earlier point (read in the camera update) |
| main+0x88e04 | 0xaa1403e0 | `Camera::WriteFollowCameraView` +0x358 | verified | join of both view-copy branches (mov x0,x20; bl 0x10f9270): x19 = follow camera, x20 = view block here (normal copy 0x88d7c..0x88de0 and the 0x27abc8 -> 0x8a6b4 branch both reach it) |
| main+0x249780 | 0xd503237f |  | verified | (x0 owner P, s0 dt; caller 0x231a54): ticks 75 objects at P+0x20 stride 0xd0, sums time into P+0x92d2c, ticks 0x249960, then 0x783c0 on the placement manager when bit0; runs a 16-byte-entry timer list (static read of the static code reading function) |
| main+0x249848 | 0x360000c0 | main+0x249780 +0xc8 | likely | inside the 120 Hz gate call path: forcing bit 0 of the gate result here makes the placement run every frame (gate result bit decides whether the placement call is made) |
| main+0x249960 | 0xd503237f |  | verified | 120 Hz gate: decides whether the follow placement runs this frame (bit 0 of the result) (called by the placement driver 0x249780 with the accumulated dt) |
| main+0x274248 | 0xf94c5408 |  | verified | (player) -> bool: bit 0 of [player+0x20a8]+0xb8; stays 1 while gliding and underwater, 0 in a normal jump unless player+0x1ec2 == 0x12 (drives the vertical deadzone enable in the follow target) |
| main+0x2f3c24 | 0xd503237f |  | likely | routine whose deltas are applied to the follow camera values (logic side) not the render view (named in the camera notes) |


### Functions: Input

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Player::IsGuestSlotInput` | main+0xbf0e0 | verified | 0xbf0e0..0xbf110 |
| `Input::AbilityNextPrev` | main+0x3151d8 | verified | static read |
| `Input::PointerModeFrame` | main+0x315e60 | verified | function-start table lists 0x315e60 with 0x315e64 inside it |
| `Input::MapActionForSlot` | main+0x705268 | verified | 0x70528c..0x705330 |
| `Input::TestAssignedKey` | main+0xfb4b3c | likely | u8 compare of the per-command key |
| `Input::InputUpdate` | main+0x1126420 | verified | 0x112653c..0x1126590; branch 0x1126544 |
| `Input::GetActionButton` | main+0x1126e18 | verified | seen in a live run |
| `Input::GetPadState` | main+0x1127400 | verified | 0x112742c..0x1127478 |
| `Input::PollGuestPad` | main+0x112a540 | verified | 0x112a540..0x112a7ec |
| `Input::GetPadStyle` | main+0x112ac60 | verified | read in the code |
| `Input::InitMouseStateBuf` | main+0x1134060 | verified | call scan |
| `Input::ReadMouseState` | main+0x11340c0 | verified | call scan |
| `Input::ReadMouseStateSecond` | main+0x1134180 | verified | call scan |
| `Input::PadStyleOtherCaller` | main+0x11358e0 | likely | reference scan |
| `Input::ReadButtonAssignRecord` | main+0x1137660 | likely | table layout derived here |

### Globals: Input

| Name | At | Sure | Evidence |
|---|---|---|---|
| `StickInputObj` | main+0x3483d40 | verified | read by the cursor ray |
| `InputMgr` | main+0x3561718 | verified | runtime |

### Fields: Input

| Name | At | Sure | Evidence |
|---|---|---|---|
| `ButtonAssignRecord.command_id` | +0x0 (2 bytes) | likely | layout partly read from 0x1137660; file matched by shape |
| `ButtonAssignRecord.text_id` | +0x1e (2 bytes) | likely | layout partly read |
| `ButtonAssignRecord.listed` | +0x28 (1 bytes) | likely | layout partly read |
| `InputMgr.action_button_table` | +0xcd8 (16 bytes) | verified | seen in a live run |
| `Player.input_lock_bytes` | +0xa9ea (4 bytes) | verified | *d in a live run: stick no longer moved the player, X opened nothing; cleared restores at once |

### Hook sites: Input

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x243ce0 | 0xd503237f |  | verified | (ch, on, id < 0x16, ...) sets/clears lock bit id at ch+0xa9ea (3 bytes); 0x25a22c tests any bit, 0x2f4120 one id; ids 8 and 0x10 with the 4th arg set build a request {0x44, u16 arg5 (1..0x161)} for 0xa8fba0 (a wait/message element); on a change calls 0x103ca3c / 0x103c914 on the UI root (key guides) (37 callers read: direct ids 1, 4 (stage start/arrival), 5, 6, 8, 0xf (trip filers 0xbd69c / 0xbdbbc, cleared at 0xb... |
| main+0x25a22c | 0x52953d48 |  | verified | ORs the 3 lock bytes at ch+0xa9ea (read) |
| main+0x2d8508 | 0x12001c28 |  | verified | (GM+0xa0 target, slot, actor) associates the actor with a slot-indexed 0x710-byte input record; no extra HID pad is created (0x2d8530..0x2d8648) |
| main+0x2f4120 | 0x7100543f |  | verified | tests one input lock id (read) |
| main+0x2fa304 | 0x940000ea | main+0x2fa174 +0x190 | verified | call to IsPointerModeAllowed inside the may-change-ability check (static read) |
| main+0x314284 | 0xf9400268 | `Action::ActionPickup` +0xe08 | verified | A-press branch: target +0x674, check 0x1cc5d8, then 0x1ca554; 0x3142f0 (IsHost, action-button pickup) is on the arm after 0x1ca554 returned 0 (read) |
| main+0x3142f0 | 0x97f63f73 | `Action::ActionPickup` +0xe74 | verified | IsHost test, census row 'action-button pickup', reached only after 0x1ca554 returned 0 (read) |


### Functions: Targeting and aim

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Targeting::IsProtectedWorldColumn` | main+0x145b8 | verified | named in the validator read |
| `Targeting::IsLargeScaleCell` | main+0x14c14 | verified | read in the query |
| `Targeting::InitEmptyShape` | main+0x9d820 | verified | static code reading code |
| `Targeting::ConstructAttackShape` | main+0x9db4c | verified | callers return 0x7226d4 (preview), 0x4232dc (live volume), 0x275050 (other actor shape); write trap named it |
| `Targeting::RebuildShapeBounds` | main+0x9db9c | verified | write trap named it for the derived fields |
| `Targeting::GetShapeAabb` | main+0x9e5b4 | likely | read around 0x409160 |
| `Targeting::ShapeOverlapsCellAabb` | main+0x9e9d4 | verified | static code reading code |
| `Target::SpawnEffect` | main+0xa5998 | likely | call from 0x59cdd8 |
| `Input::UpdateMouseModeState` | main+0x31618c | verified | call at 0x316590 (detector); restore returns to 0x316288 |
| `Input::DetectMouseJoycon` | main+0x318c1c | verified | asks the remembered side's mouse state (0x11340c0), then the other side |
| `Targeting::MouseCursorRay` | main+0x31935c | verified | read in the code |
| `Targeting::GridRayCast` | main+0x319de0 | verified | called from 0x31935c |
| `Player::InitNearbyComponent` | main+0x3dd21c | verified | read in the code |
| `Player::UpdateNearbyComponent` | main+0x3de1e4 | verified | read in the code |
| `Target::SelectNearbyCandidate` | main+0x3df3e0 | verified | read in the code |
| `Target::GameplayQueryConsumer` | main+0x3e5c44 | verified | read in the code |
| `Target::ActorConeSelect` | main+0x3fc460 | verified | static read |
| `Target::InteractionQueryGate` | main+0x3fc81c | verified | read in the code |
| `Targeting::PlacementValidityPath` | main+0x3fd5b0 | verified | read in the code; its caller was not found |
| `Target::AdjustCellForFootprint` | main+0x3fdadc | verified | read in the code; calls 0x58fb38 |
| `Target::DirectionAngleThreshold` | main+0x3fdf64 | verified | static read |
| `Targeting::PartPreviewFacing` | main+0x3fea20 | verified | read in the code |
| `Target::OfferTarget` | main+0x3ffa84 | verified | target switch read |
| `Targeting::PickObjectUnderAim1` | main+0x4010c0 | verified | read in the code |
| `Targeting::PickObjectUnderAim2` | main+0x4038c0 | verified | read in the code |
| `Targeting::PickObjectUnderAim3` | main+0x403d20 | verified | read in the code |
| `Targeting::ReadsMouseHitPosition` | main+0x4043a8 | verified | read in the code |
| `Target::RefreshPreviewTargets` | main+0x4050a4 | verified | write trap on player+0x36a2 and code read |
| `Target::CarriedPartPreview` | main+0x405240 | verified | seen as a ghost in a capture |
| `Target::PreviewRefreshSubCall` | main+0x406e14 | likely | call from 0x2de8d4 |
| `Target::HeldItemCommandPreview` | main+0x407954 | verified | static read; no ordinary terrain-block placement captured |
| `Target::AbilityPreview` | main+0x407ed8 | verified | read in the code |
| `Target::HeldItemPreviewHandlerCall` | main+0x4084f0 | verified | static read |
| `Target::SubmitHeldItemOutline` | main+0x40858c | verified | read in the code |
| `Target::PreviewCellBlockLookup` | main+0x4089ac | verified | read in the code |
| `Target::PreviewShapeCaller` | main+0x408c90 | verified | static code reading caller scan |
| `Target::SmashMultiCellPreview` | main+0x409160 | verified | write trap on the real XYZ stores, not just reset stores |
| `Target::CommandAbilityPreview` | main+0x40a12c | verified | write trap: 52 writes per XY pair and Z over a run, caller return 0x40a380 |
| `Target::IsCellDestructible` | main+0x40a6e8 | verified | called by the smash ability preview and the damage processor 0x4296b4 |
| `Target::CommandPreviewWrapper` | main+0x40b05c | verified | read in the code |
| `Target::CommandPreviewOutline` | main+0x40b12c | verified | read in the code |
| `Target::ValidateMultiCellTarget` | main+0x40b9a0 | verified | read in the code |
| `Target::PreviewHandlerWrapper3` | main+0x40e54c | verified | read in the code |
| `Targeting::InitAttackVolume` | main+0x423208 | verified | write trap on the first slot shape |
| `Targeting::TickAttackVolume` | main+0x423564 | verified | static code reading code |
| `Targeting::EvaluateWorldDamage` | main+0x423920 | verified | read in the code |
| `Targeting::FindAttackVolume` | main+0x4251c0 | likely | read from 0x6e7df8 |
| `Target::VolumeFlagsTick` | main+0x4254e0 | verified | bounded runtime trap list |
| `Targeting::ReleaseAttackVolume` | main+0x425ba0 | verified | read in the cleanup |
| `Targeting::AllocAttackVolume` | main+0x426ec0 | verified | explicit address math in the static code reading |
| `Targeting::QueueBlockDamage` | main+0x427438 | verified | read in the code |
| `Targeting::ProcessDamageRequests` | main+0x4294b0 | verified | static call chain; vtable 0x32522b8 |
| `Targeting::ProcessDamageStep` | main+0x429510 | verified | static call chain |
| `Targeting::DamageProcessorVf20` | main+0x429688 | verified | vtable 0x32522b8 entry |
| `Targeting::ApplyBlockDamage` | main+0x4296b4 | verified | static call chain |
| `Targeting::DamageProcessorVf28BatchPlace` | main+0x42a900 | verified | vtable entry; converts player position to a cell |
| `Targeting::MutateBlock` | main+0x42b188 | verified | static call chain |
| `Target::GetOutlineStyle` | main+0x4f5938 | likely | called from 0x40b12c |
| `Targeting::BreakTargetCollector` | main+0x588694 | verified | read in the code |
| `Target::BreakTargetCollector` | main+0x58889c | verified | static read |
| `Target::PlacementCollector` | main+0x58aac0 | verified | static read and exact assembly |
| `Target::PlacementExecute` | main+0x58d220 | likely | static read |
| `Target::ScreenModeCellDamage` | main+0x591478 | verified | static read; association with the rock-break tool unresolved |
| `Target::CommonTargetCollector` | main+0x5915d8 | verified | static read; not the break command |
| `Target::RayBasedSelector` | main+0x591a00 | verified | static read; tool name unresolved |
| `Target::InteractionCellCommand` | main+0x598b14 | verified | read in the code; tool name unresolved |
| `Target::InteractionCellHandler` | main+0x598de4 | verified | call relation |
| `Target::AbilityOneValidate` | main+0x59bd4c | verified | actions read statically; ids from runtime tables |
| `Target::SpawnCellMarkerEffect` | main+0x59cdd8 | verified | read in the code |
| `Target::AbilityOneMutate` | main+0x59dd78 | verified | call relation |
| `Target::RototillerValidate` | main+0x59fb18 | verified | runtime capture and exported tables |
| `Target::CellConsumer3E5C44` | main+0x59fb50 | verified | call relation |
| `Target::RototillerExecute` | main+0x5a0644 | verified | runtime capture and exported tables |
| `Target::WaterGunValidateEntry` | main+0x5a064c | verified | screenshots, snapshots and tables matched |
| `Target::GroundSurfaceTargetCommand` | main+0x5a0658 | verified | read in the code; execution 0x5a1100 |
| `Target::WaterGunExecute` | main+0x5a1100 | verified | tables and capture pairing |
| `Player::GetEffectBlock` | main+0x6671ec | verified | read in the code |
| `Target::NoopValidate` | main+0x6678a0 | verified | vtable 0x325a390 |
| `Targeting::BuildSwingLiveShape` | main+0x6d9b40 | verified | read in the code and a rig diag that showed w = 1 on every smash swing |
| `Targeting::LiveHitGroundSnap` | main+0x6dd2e0 | verified | read in the code |
| `Target::SmashAnimationStart` | main+0x6e6504 | verified | static plus runtime |
| `Target::AttackStateCleanupA` | main+0x6e68b8 | verified | static read |
| `Targeting::LiveAttackCollisionUpdate` | main+0x6e7df8 | verified | read statically; does not queue damage itself |
| `Target::AttackStateCleanupB` | main+0x6e875c | verified | static read |
| `Targeting::BuildDamageRecord` | main+0x6ed67c | verified | read in 0x423208 |
| `Targeting::BuildShapeDescriptor` | main+0x6ed9c4 | verified | read in the shape constructor code |
| `Target::PickRowHelper` | main+0x6f77b0 | verified | static static code reading and disassembly; 17 references |
| `Targeting::ScaleAttackShapeMatrix` | main+0x711840 | likely | read in the shape code |
| `Targeting::BuildAttackTransform` | main+0x719ec0 | verified | read in the shape code |
| `Targeting::BuildSwingPreviewShape` | main+0x721e40 | verified | callers 0x408c90 and 0x409160 |
| `Targeting::SecondLiveAttackShapePath` | main+0x7316dc | verified | call relation; tool association unresolved |
| `Targeting::UnprojectPointer` | main+0x91cd80 | verified | rig runs: pinned at W/2,H/2 gives a ray along the look direction |
| `Target::SubmitOutlineCell` | main+0x932460 | verified | static read |
| `Target::HighlightEnd` | main+0x932d28 | verified | static code reading code |
| `Targeting::ReachSphereTest` | main+0x111b4d8 | verified | called by the cursor ray |
| `Targeting::ShapeBoundsHelper` | main+0x190d508 | likely | named in the type 8 reach analysis |

### Globals: Targeting and aim

| Name | At | Sure | Evidence |
|---|---|---|---|
| `CardinalOffsets16` | main+0x2803560 | verified | raw bytes and the static code reading indexing |
| `OrientationMap` | main+0x2808b85 | verified | raw bytes and callers |
| `CardinalOffsets8` | main+0x280c901 | verified | raw bytes and the query |
| `WorldDamageProcessorVtable` | main+0x32522b8 | verified | xrefs at 0x32522d0 and 0x32522d8 |
| `Command5Vtable` | main+0x325a390 | verified | constructor and static code reading read |
| `Command52Vtable` | main+0x325ab78 | verified | constructor read |
| `LargeScaleObjGot` | main+0x3483b58 | verified | read by the mouse gate and the query |
| `OutlineRootGot` | main+0x3483bc8 | likely | read by the mouse gate and the rebuild; roles of the values open |
| `OutlineRoot` | main+0x3561900 | verified | passed to 0x9328e0 by the preview refresh |

### Fields: Targeting and aim

| Name | At | Sure | Evidence |
|---|---|---|---|
| `ActionComponent.command_work_x` | +0x54 (2 bytes) | verified | 0x27da60 passes +0x48; 0x589580 writes work+0xc; 0x59d4c0 reads it |
| `ActionComponent.target_orientation` | +0x5a (1 bytes) | verified | 0x589580 writes work+0x12 |
| `ActionComponent.owner` | +0x978 (8 bytes) | verified | read in the code |
| `ActionComponent.action_id` | +0x984 (2 bytes) | verified | matched against tool screenshots and exported action tables |
| `AttackRecord.flags` | +0x58 (4 bytes) | verified | set in 0x6e7df8 |
| `AttackRecord.selected_cell` | +0x278 (12 bytes) | verified | 0x6e7df8 read statically; not trapped in runs |
| `AttackVolume.damage_record` | +0xd0 (24 bytes) | verified | read in 0x423208 |
| `AttackVolume.shape_backup` | +0x6520 (80 bytes) | verified | read in 0x423208 |
| `AttackVolume.damage_meta_ptrs` | +0x6570 (8 bytes) | verified | read in 0x423208 |
| `AttackVolume.owner_key` | +0x6578 (2 bytes) | verified | read order in 0x423208 |
| `AttackVolume.active_flags` | +0x6588 (1 bytes) | verified | volume pool scans and the write trap |
| `Player.action_comp` | +0x18b8 (8 bytes) | verified | used by StartAction and the command handlers |
| `Player.owner_key` | +0x27fe (2 bytes) | verified | compared with the incoming owner pointer at the volume constructor |
| `Player.preview_context` | +0x2ac0 (8 bytes) | verified | 0x288b3c passes this |
| `Player.preview_category` | +0x35b4 (4 bytes) | verified | set in 0x407ed8 and snapshots |
| `Player.preview_refresh_timer` | +0x35b8 (4 bytes) | verified | read in 0x4050a4 |
| `Player.stored_swing_position` | +0x35c0 (16 bytes) | verified | a rig diag showed w = 1 on every smash ability swing; attack pool records have a separate +0x35c0 (written by 0x712670 / 0x716760) |
| `Player.preview_cell_xyz` | +0x36a2 (6 bytes) | verified | write trap: stores by 0x409160, 0x40a12c and the reset 0x4050a4 |
| `Player.preview_prev_cell_xyz` | +0x36a8 (6 bytes) | verified | trapped at the selected-watch offsets |
| `Player.preview_list_nonempty` | +0x36b2 (1 bytes) | verified | write trap offset +0x22; cleared by the reset |
| `Player.vertical_mode` | +0x3770 (4 bytes) | verified | corrected reading of the query stack slot |
| `Player.nearby_component` | +0x38d0 (8 bytes) | likely | constructor and update read; role not labelled further |
| `Player.effect_cell_cache` | +0x3960 (16 bytes) | likely | 0x59cdd8 compares and stores the target, spawns the effect at the cell centre |
| `Player.effect_cell_cache_x` | +0x3964 (2 bytes) | likely | 0x59cdd8; player vf+0x3e8 is 0x6671ec returning this |
| `Player.ability_raw` | +0x396a (1 bytes) | verified | read by 0x2fa9a4; paired with screenshots and action ids |
| `Player.placement_rotation_mode` | +0x53a8 (4 bytes) | verified | read in the code |
| `Player.screen_hit_cell` | +0x5a20 (6 bytes) | verified | copied from the ray result; default consumers recompute through 0x2e19a0 |
| `Player.screen_adjacent_cell` | +0x5a26 (6 bytes) | verified | same function as +0x5a20 |
| `Player.screen_normal_x` | +0x5a2c (2 bytes) | verified | static read |
| `Player.local_index` | +0x5a39 (1 bytes) | verified | checked in 0x2fa6ac |
| `Player.screen_valid_flags` | +0x5a7c (3 bytes) | verified | read in 0x2db474 and 0x2f3be0; ordinary-mode captures had valid flags 0 |
| `Player.screen_adjacent_valid` | +0x5a7d (1 bytes) | verified | read in 0x2db474 |
| `Player.adjacent_latch` | +0x5a7e (1 bytes) | verified | static read of 0x2db474 |
| `Player.adjacent_restepped_flag` | +0x5a7f (1 bytes) | verified | small function 0x2f3be0 |
| `Player.screen_ranges` | +0x5a9c (8 bytes) | verified | constructor 0x2d6ee0 and runtime tuning dump |
| `Player.preview_mode_flag` | +0x5ab4 (1 bytes) | verified | wrappers set it, call vf+0x10, clear it |
| `Player.current_action_id` | +0x5ac2 (2 bytes) | verified | snapshot parsing at frames 17115/17130 |
| `Player.screen_ray_world_hit` | +0x5ad0 (16 bytes) | likely | stores at the end of 0x2db474 |
| `Player.screen_marker_cell_x` | +0x5ae0 (2 bytes) | likely | stored before the solid cast in 0x2db474 |
| `Player.interaction_valid` | +0xa9f4 (4 bytes) | verified | 0x2f7340 |
| `Player.mouse_hit_cell` | +0xaa30 (6 bytes) | verified | stored by 0x315e64, read by 0x588694 |
| `Player.mouse_adjacent_cell` | +0xaa36 (6 bytes) | verified | read by the query and 0x3fd5b0 |
| `Player.mouse_hit_point` | +0xaa40 (16 bytes) | verified | read in the object pickers |
| `Player.mouse_swing_position` | +0xaa50 (16 bytes) | verified | read by 0x721e40 / 0x6d9b40 |
| `Player.mouse_hit_world` | +0xaa60 (16 bytes) | verified | read in the code |
| `Player.mouse_timer` | +0xaa70 (8 bytes) | verified | read in 0x2fa8b0 |
| `Player.mouse_detect_count` | +0xaa78 (4 bytes) | verified | detector 0x318c1c |
| `Player.mouse_detect_side` | +0xaa7c (4 bytes) | verified | detector |
| `Player.mouse_saved_ability` | +0xaa80 (1 bytes) | verified | 0x2fa8b0 |
| `Player.mouse_mode_on` | +0xaa81 (1 bytes) | verified | read by every mouse-mode consumer |
| `Player.footprint_cache` | +0xaa90 (4 bytes) | verified | read in 0x3fdadc |
| `Save.option_bits` | +0x6d8310 (1 bytes) | likely | read at the gate end |
| `Save.feature_unlock_flags` | +0x13d40c0 (1 bytes) | likely | required by the mouse gate and mouse frame |
| `Shape.type8_radius` | +0x8c (4 bytes) | verified | capture of 44 active records |
| `Shape.type` | +0xa6 (1 bytes) | verified | 0x9db4c, 0x9e9d4 (type-1 unsigned bound reject) |
| `TuningTable0.direction_angles` | +0x1fc (12 bytes) | verified | read in 0x3fdf64 |
| `TuningTable0.query_scan_counts` | +0x20c (12 bytes) | verified | query branches and run values |
| `TuningTable0.object_scan_counts_b` | +0x210 (8 bytes) | verified | query add offsets 528 and 532 |
| `TuningTable0.screen_range` | +0x218 (8 bytes) | verified | constructor and runtime |
| `TuningTable0.preview_refresh_ms` | +0x250 (12 bytes) | likely | read in 0x4050a4 (the same values as table index 0x94..0x96) |
| `TuningTable0.mouse_reach_cells` | +0x9f8 (4 bytes) | verified | values read from runs |
| `TuningTable0.mouse_timer_ms` | +0x9fc (4 bytes) | verified | read in 0x2fa8b0 |
| `TuningTable0.mouse_detect_threshold` | +0xa00 (4 bytes) | verified | read in the detector; value from a run |
| `TuningTable1.nearby_limits` | +0x70 (24 bytes) | verified | read in 0x3df3e0 |
| `TuningTable1.pitch_band_edges` | +0x414 (20 bytes) | verified | logged in a run |

### Hook sites: Targeting and aim

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x24b860 | 0xd503237f |  | verified | terrain/part collision and body pool query for a shape; also used by the interaction cone selection (called from 0x423564, 0x6e7df8, 0x3fc460) |
| main+0x275050 | 0x52800020 |  | verified | call of 0x9db4c for another actor's shape (role not investigated) (static code reading caller scan) |
| main+0x27e5d8 | 0x79130a7c | main+0x27da60 +0xb78 | likely | action start: the character is turned toward the target here (view held for the action) (named as the action-start turn point) |
| main+0x288b3c | 0xd503237f |  | verified | player update: passes player+0x2ac0 to the per-player preview refresh 0x2de8d4 (read in the player manager caller) |
| main+0x2da9c0 | 0xb4003fa1 |  | verified | (player+0x2800, player) casts actor/interaction query volumes along the heading; endpoints held at +0x2870/+0x2880/+0x2890; calls 0x3fc460/0x3fc81c and the body pool; not the terrain cell picker (static read) |
| main+0x2db474 | 0xd503237f |  | verified | optional screen picker inside local player update 0x2d9b20: unprojects the render-matrix ray, calls 0x20080 with flags 0x50/0x20, writes the player+0x5a20.. screen fields (static; repeated +0x5a7c reset seen at runtime) |
| main+0x2dba5c | 0x97f51189 | main+0x2db474 +0x5e8 | verified | existing native ray call with x0 = sp+32, x1 = x29-48, w2 = 0x20 (ray callers 0x2dba14 / 0x2dba60 check result+0x3f) (call site read) |
| main+0x2dbcb0 | 0xd503237f |  | likely | in special save mode 1 turns the player toward the stored world hit and updates a player subcomponent (+0x1bf0/+0x1c00) from the placement cell in world units (read in the code) |
| main+0x2de8d4 | 0xd503237f |  | verified | (ctx = player+0x2ac0, player, s0 = dt): per-player outline update; calls 0x4050a4, 0x405240, 0x406e14 unless game-state bit 5 / camera flags disallow (read in the code) |
| main+0x2e19a0 | 0xd503237f |  | verified | (x0 = player+0x2800 context, x1 = player, x2 = out, w3 mode ...) forward-cell query; out: i32 x,y,z; u8 orientation at +0xc; u16 blockId at +0xe; flags at +0x10 (static static code reading; flags are replaceability/parts predicates, not a has-target bit) |
| main+0x2e19f8 | 0xf9400388 | main+0x2e19a0 +0x58 | likely | a site inside the shared target query (earlier notes listed it as a function) (function-start table) |
| main+0x2e1a14 | 0xf9400388 | main+0x2e19a0 +0x74 | verified | right after the character heading call (s0 = heading, x28 = character); everything after takes its facing from s0 (a replacement here made water ability preview follow the camera in a run) |
| main+0x2e1d74 | 0x9410568f | main+0x2e19a0 +0x3d4 | verified | the query's call to the row helper 0x6f77b0 (pitch band -> row) (read in the code) |
| main+0x2e1db4 | 0x9400623e | main+0x2e19a0 +0x414 | verified | the query's mouse-mode check (bl 0x2fa6ac); mouse branch 0x2e1dbc..0x2e1de4 copies ch+0xaa36 as the base cell, band 0, mode 3 (disassembly) |
| main+0x2e1de8 | 0x290ed7f6 | main+0x2e19a0 +0x448 | verified | join once the start cell is final (x28 char, start cell s16 x at [x29-0xb8], y at -0xb6, z at -0xb4); the row band is applied after it; query LR = rd64(x29+8) (disassembly) |
| main+0x2e1ff8 | 0x51000ee8 | main+0x2e19a0 +0x658 | verified | before the mode/tool scan; candidate s16 XYZ at [x29-0xb8/-0xb6/-0xb4], x28 player, x26 output, request mode w23; too early to override the final cell (later code shifts rows and fallbacks) (static read of the query) |
| main+0x2e2c80 | 0x7940f3a3 | main+0x2e19a0 +0x12e0 | verified | main candidate convergence after default horizontal/vertical selection: candidate XYZ at [x29-0xb8/-0xb6/-0xb4], facing at [x29-0xbc], w27 material id; next stage copies candidate to SP+0xf0..0xf4 for parts footprint, 0x2057b8 and special validity (static read; modes 3..7 can early-return before it) |
| main+0x2e31ec | 0x910843ff | main+0x2e19a0 +0x184c | verified | the query's single epilogue (before SP += 0x210); SP there = entrySP - 0x280; all early returns reach it (static code reading code) |
| main+0x2f319c | 0xd503237f |  | verified | chooses the extra horizontal cell direction (or 0xff) from heading and fractional position with angle thresholds (calls 0x3fdf64 for adjacent headings) (read in the code; reads the stick and position) |
| main+0x2f3be0 | 0x528b44c8 |  | verified | (player) adds the stored normal (+0x5a2c) to the adjacent cell (+0x5a26) and sets +0x5a7f (three signed16 adds in a small function) |
| main+0x2f43ec | 0xd503237f |  | likely | chooses facing query vs persistent screen-ray path from unlock/save flags, camera manager +0xccc[player] and input bytes +0x23e/+0x23f; caller flags alter it (read in the code; a different mode from the Joy-Con mouse mode) |
| main+0x2f7340 | 0xd503237f |  | verified | A-button nearby-object interaction: stores valid flag +0xa9f4 and world centre +0xaa00; calls the query at LR 0x2f73a8 (static read) |
| main+0x2f85f0 | 0xd503237f |  | verified | (ch, id): sets the selected ability (callers 0x2f2058, 0x2f9030/0x2f90dc (next/prev), 0x2fa8b0 (x2), 0x315e64, 0x31618c, 0x3bcca8, 0x494bd4, 0x5a5aa0, 0xfb0800/0xfb58a0/0xfb6460 (UI), 0x1004700/0x1004fa0) |
| main+0x2fa174 | 0xd503237f |  | verified | gate of the next/previous ability calls (0x2f9030 / 0x2f90dc in 0x3151d8); returns 0 while mouse mode is on (with the gate answering no, LEFT never changed the ability; answered yes it did) |
| main+0x2fa6ac | 0xd503237f |  | verified | gate for the game's mouse mode: needs save+0x13d40c0 bit 7, a pad object, pad style == two Joy-Cons, first local player only, return of save+0x6d8310 bit 0 (read in the code; blocks mouse mode on a full-key pad before the detector runs) |
| main+0x2fa6f8 | 0x7100041f | main+0x2fa6ac +0x4c | verified | compare of the pad style result (0x112ac60 must be 1 = two detached Joy-Cons); call at 0x2fa6f4 (read in the gate) |
| main+0x2fa8a0 | 0xa9424ff4 | main+0x2fa6ac +0x1f4 | verified | read of the save option byte (bit 0) at the end of the mouse gate (gate returns save+0x6d8310 bit 0) |
| main+0x2fa8b0 | 0xd503237f |  | verified | (ch, on): writes ch+0xaa81; on (and save+0x6d8310 bit 0): saves ability in ch+0xaa80 (7 saved as 2), switches to ability 4 via 0x2f85f0, shows the cursor UI (read in the code; option bit tested at 0x2fa8ec) |
| main+0x2fa8ec | 0x36000568 | main+0x2fa8b0 +0x3c | verified | tbz on the save option byte bit 0 at turn-on: bit set -> save ability, force smash ability (bl 0x2f85f0 at 0x2fa91c), pointer UI, timer (disassembly) |
| main+0x2fa9a4 | 0xd503237f |  | verified | reads the raw selected ability byte player+0x396a (read in the code) |
| main+0x315e64 | 0xd503237f |  | verified | mouse frame per local player (needs save+0x13d40c0 bit 7, ch+0xaa81, 0x2fa6ac): forces ability back to 4 unless it is 4, 0x16 or 0x20 (switch call return 0x315f28) |
| main+0x3fd75c | 0x97fbf3d4 | `Targeting::PlacementValidityPath` +0x1ac | verified | mouse branch of the placement validity fallback (x21 = ch+0xaa36) (disassembly) |
| main+0x3fd798 | 0x13003f08 | `Targeting::PlacementValidityPath` +0x1e8 | likely | candidate join of the placement validity fallback (flag [sp+0x1c] = 1) (disassembly) |
| main+0x3fe150 | 0xd503237f |  | verified | parts / slate placement path calling the row helper 0x6f77b0 directly (call at 0x3fe3b8), not the target query (read in the code) |
| main+0x3ff400 | 0x97fbecab | `Targeting::PartPreviewFacing` +0x9e0 | verified | mouse branch of the facing preview (object picking, not cells) (read in the code) |
| main+0x405178 | 0xb900012a | `Target::RefreshPreviewTargets` +0xd4 | verified | the reset store of the preview cell inside 0x4050a4 (x20 = context, w10 = packed x,y) (store of the reset value into context+0xbe2) |
| main+0x407edc | 0xd503237f | `Target::AbilityPreview` +0x4 | verified | the preview context state function also branches on the character number: 0x128 (magnet rise), 0x1f (surf), 0x99 via 0x377cc(0x99) (glide) (branches at 0x407f10, 0x407fc8, 0x40803c) |
| main+0x40a388 | 0xb9000109 | `Target::CommandAbilityPreview` +0x25c | verified | the store of the preview cell inside 0x40a12c (x19 = context, w9 = packed x,y) (store seen in the ability preview path) |
| main+0x4232dc | 0x321a02e8 | `Targeting::InitAttackVolume` +0xd4 | verified | return address of the shape constructor call in live volume init: saved x19 volume, x22 attack metadata pointer, x23 flags, x25 pointer to the owner u16 key (compare with the local player id at +0x27fe) (static; samples consistent at runtime) |
| main+0x424340 | 0xb940ebec | `Targeting::EvaluateWorldDamage` +0xa20 | verified | return address of the damage queue call 0x427438 in the world damage evaluator (call relation) |
| main+0x588778 | 0xd10083a1 | `Targeting::BreakTargetCollector` +0xe4 | verified | join of the mouse branch and the facing pick (cell at [x29-0x20/-0x1e/-0x1c]) (disassembly) |
| main+0x58894c | 0x394172a8 | `Target::BreakTargetCollector` +0xb0 | verified | command kind 5 screen path: reads player+0x5a7c then the hit XYZ (read in the code) |
| main+0x58a708 | 0x72001e9f | `Target::PlacementCommandUpdate` +0x1188 | likely | a site inside the placement command (earlier notes listed it as a function) (function-start table) |
| main+0x58b06c | 0x297ba7a8 | `Target::PlacementCollector` +0x5ac | verified | x22 player, w23 item; the adjacent cell is stored as int32 XYZ at x29-0x24/-0x20/-0x1c; cardinal orientation at FP-0x18; ordinary kind-1 secondary bit1 at FP-0x14 stays 0 (static read; native converts to short output and calls 0x40e984, 0x589580, 0x58b100) |
| main+0x58b700 | 0x910643ff | `Target::ValidatePlacement` +0x600 | verified | normal epilogue of the placement validator (assembly) |
| main+0x58c170 | 0xb940b3f7 | `Target::ValidatePlacement` +0x1070 | likely | a site inside the placement validator (earlier notes listed it as a function) (function-start table) |
| main+0x6d9d70 | 0xaa1303e0 | `Targeting::BuildSwingLiveShape` +0x230 | verified | right after the ldr of the transform heading (s8) in the live hit; there x19 is not the local player, so a heading change here never takes effect (a rig diag showed the follow camera pointer was 0 for x19) |
| main+0x6d9fdc | 0x1e204100 | `Targeting::BuildSwingLiveShape` +0x49c | verified | call of 0x719ec0 in the live swing shape path (call relation) |
| main+0x6da4a0 | 0x39400e88 | `Targeting::BuildSwingLiveShape` +0x960 | verified | mouse branch of the live swing: needs aa84 else no shape; position from ch+0x35c0 (disassembly) |
| main+0x6da580 | 0xa93827a8 | `Targeting::BuildSwingLiveShape` +0xa40 | verified | copy of the live position to [x29-0x80] taking ch+0x35c0 when its w is 1 (disassembly) |
| main+0x6da59c | 0xa93827a8 | `Targeting::BuildSwingLiveShape` +0xa5c | verified | normal-path copy of the live swing position to [x29-0x80] (disassembly) |
| main+0x6da610 | 0x1e204100 | `Targeting::BuildSwingLiveShape` +0xad0 | verified | live swing: after the position is chosen (x27 character, position vec4 at [x29-0x80]); later copied into the attack record at pool+i*0x110+0x35c0 (disassembly and a rig run) |
| main+0x6dad00 | 0x12003d09 | `Targeting::BuildSwingLiveShape` +0x11c0 | verified | end of the live swing function (bound of a disassembly dump) (function end) |
| main+0x6e6818 | 0xb85bc3a2 | `Target::SmashAnimationStart` +0x314 | verified | call of the volume allocator 0x426ec0 (a second call at 0x6e688c) (call relation) |
| main+0x6e688c | 0x6d4b23e9 | `Target::SmashAnimationStart` +0x388 | verified | second call of the volume allocator 0x426ec0 (call relation) |
| main+0x6f7918 | 0x340000f5 | `Target::PickRowHelper` +0x168 | verified | pitch value s5 is final here (x22 character, w21 extremes, s4/s2/s1/s3/s0 the bands); replacing s5 changes the picked row (disassembly 0x6f78d0..0x6f7914) |
| main+0x7220dc | 0x14000002 | `Targeting::BuildSwingPreviewShape` +0x29c | verified | right after the ldr of the character transform heading (s9 = heading, x22 = character) in the swing preview (disassembly) |
| main+0x722260 | 0xf94017e3 | `Targeting::BuildSwingPreviewShape` +0x420 | verified | swing preview's read of the character position (x0/x1 after vf+0x140 at 0x72225c) (disassembly) |
| main+0x7223c8 | 0x97ff54fa | `Targeting::BuildSwingPreviewShape` +0x588 | verified | swing preview's call to the row helper 0x6f77b0 (y only) (disassembly) |
| main+0x7226a0 | 0xf9400be8 | `Targeting::BuildSwingPreviewShape` +0x860 | verified | start of the mouse branch of the swing preview (0x7226a0..0x7226b8; position := ch+0xaa50 when aa84) (disassembly) |
| main+0x7226ac | 0x52954608 | `Targeting::BuildSwingPreviewShape` +0x86c | verified | mouse-mode position write in the swing preview (0x7226ac..0x7226b8: [x29-0x60] := ch+0xaa50) (disassembly) |
| main+0x7226bc | 0x1e204120 | `Targeting::BuildSwingPreviewShape` +0x87c | verified | join right before the shape constructor 0x9db4c: x22 character, position vec4 at [x29-0x60], s0=s9 heading, x23 out shape (disassembly) |
| main+0x7226d4 | 0xf94027f3 | `Targeting::BuildSwingPreviewShape` +0x894 | verified | return address of the 0x9db4c call in the predicted preview (saved x22 = player, w28 = ability id, x23 = outShape, metadata pointer at sp+72) (static code reading caller scan) |
| main+0x7226e0 | 0x51000509 | `Targeting::BuildSwingPreviewShape` +0x8a0 | verified | end of the swing preview function (bound of a disassembly dump) (function end) |
| main+0x7317bc | 0xf9400660 | `Targeting::SecondLiveAttackShapePath` +0xe0 | verified | caller return address of the second live attack shape path (call relation) |


### Functions: The player and the player manager

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Player::LocalSlotCount` | main+0x1149c | verified | shared helper at 0x1149c..0x114bc |
| `Player::IsGuestSlot` | main+0x168e4 | verified | read at 0x168e4..0x16914 |
| `Player::GetActorCell` | main+0x84f64 | likely | call at 0x78b7f4..0x78b804 |
| `Player::IsTwoSlotOrEnding` | main+0xbf14c | verified | 0xbf14c..0xbf21c |
| `Player::IsGuestSlotOrEnding` | main+0xbf1bc | verified | 0xbf14c..0xbf21c |
| `Ability::CheckAbility` | main+0x113f10 | verified | listing 0x113f10..0x113fb8, 0x113fc0..0x114104 |
| `Ability::IsSpecialtyKindUnlocked` | main+0x1143a8 | verified | branches read |
| `Ability::CheckAbility79Or132` | main+0x1143f0 | verified | listing; callers in UI and shop code |
| `Ability::CheckAbility149Or150` | main+0x1620e0 | verified | listing partly read |
| `Player::SmallPlayerHelperB` | main+0x330614 | verified | call graph |
| `Player::BuildLookCandidates` | main+0x3c6c20 | verified | 0x3c6c20..0x3c7488 |
| `Player::CompareRecordUserIdB` | main+0x4ea500 | guess | compare seen in the listing |
| `Player::PlaceBuildTool` | main+0x593120 | verified | read |
| `Action::FieldAbility1Execute` | main+0x59d4c0 | verified | call lists: neither it nor 0x59dd78 calls 0x214974 or 0x2159c0 |
| `Player::GetWantedForm` | main+0x6671b0 | verified | entry hooks on it held a form in runs |
| `Player::SetWantedForm` | main+0x6671bc | verified | forcing the form here held it in runs |
| `Player::GetNetSlot` | main+0x66725c | verified | three-instruction body |
| `Player::IdleCheck` | main+0x6d5374 | verified | hooked answer changed idle behaviour in a run |
| `Player::IsLocalHandle` | main+0x6f7aa0 | verified | 0x6f7aa0 |
| `Player::RequestLocalPlayerCount` | main+0x8c9cfc | verified | callers: GameShare state 3/5/end and loader step 0x244a80 |
| `Player::ApplyLocalPlayerCount` | main+0x8c9d08 | verified | 0x8c9cfc..0x8c9d74 |

### Globals: The player and the player manager

| Name | At | Sure | Evidence |
|---|---|---|---|
| `AbilityUpgradeCallbackTable` | main+0x322d6d8 | verified | pointer-table row |
| `PlayerVtable` | main+0x322fda8 | verified | read from the actor constructor and the virtual tests |
| `PlayerListPtr` | main+0x3483b90 | likely | read in the talk condition terms |
| `ActorMgrPtr` | main+0x3483bd0 | verified | used by 0x281360 lookups |
| `TwoPlayerSwitchPtr` | main+0x3561880 | verified | about 111 direct reads in 95 functions; object made by 0xba3b80 (ctor 0x8cb468) |
| `PlayerMgr` | main+0x3561928 | verified | probe plus readers 0x2765b0, 0x2e3e1c, 0x27da60 and the net-create path |

### Fields: The player and the player manager

| Name | At | Sure | Evidence |
|---|---|---|---|
| `ActionComponent.start_cleared` | +0x980 (4 bytes) | verified | 0x27d9a4 |
| `ActionComponent.start_params` | +0x988 (60 bytes) | verified | 0x27da60 |
| `ActionComponent.item_info_copy` | +0x9c8 (16 bytes) | likely | read in the code |
| `ActionComponent.flags` | +0x9df (2 bytes) | likely | read in the code |
| `ActionComponent.command_done` | +0x9e1 (3 bytes) | likely | read in the code |
| `Player.other_player_item_records` | +0x1a8 (24 bytes) | verified | user scan |
| `Player.slot_mask` | +0x204 (1 bytes) | verified | user scan |
| `Player.action_lock_timer` | +0x1914 (4 bytes) | verified | read in 0x27da60 |
| `Player.action_1c_cooldown` | +0x1934 (4 bytes) | verified | read in 0x27da60 |
| `Player.mode_state` | +0x1eb0 (16 bytes) | verified | change 0x276d10 -> 0x3ee8fc; per frame 0x26a81c -> 0x3ee1a8 |
| `Player.transform_block` | +0x20b0 (208 bytes) | verified | 0x2fc918 copies 12 qword pairs |
| `Player.position` | +0x20c0 (16 bytes) | verified | read as the player's position by many users |
| `Player.heading` | +0x2404 (4 bytes) | verified | matched the movement direction in a scripted run |
| `Player.form_request` | +0x3778 (24 bytes) | verified | writing motion, go, form in that order changes the form |
| `Player.pending_action_id` | +0x3860 (2 bytes) | likely | 0x298b20 |
| `Player.local_mode_byte` | +0x5a34 (1 bytes) | verified | vtable 0x322fda8 |
| `Player.form` | +0x5a44 (2 bytes) | verified | peeked 1 for the human form and 2 for another form |
| `Player.form_wanted` | +0x5a46 (2 bytes) | verified | second half of the same peek |
| `Player.last_item_action_ids` | +0x5a6a (8 bytes) | likely | static code reading |
| `PlayerMgr.player_pool` | +0x10 (8 bytes) | verified | slot*0xab10 arithmetic in the player creator and pool size in init |
| `PlayerMgr.kind3_pool` | +0x20 (8 bytes) | verified | pool size and creator |
| `PlayerMgr.kind4_pool` | +0x28 (8 bytes) | verified | pool size and creator |
| `PlayerMgr.player_actors` | +0x30 (32 bytes) | verified | 1,203 functions read it |
| `PlayerMgr.second_player` | +0x38 (8 bytes) | verified | creator 0x28b5e0 (static) and two game processes in a session of two (live) |
| `PlayerMgr.handle_array_a` | +0x2d0 (2 bytes) | verified | init descriptors |
| `PlayerMgr.player_handle_array` | +0x366 (2 bytes) | verified | init stores at 0x287e48/0x287e54 |
| `Save.guest_look_slot1` | +0x250c08 (8 bytes) | likely | read by the look generator |
| `TwoPlayerSwitch.local_players_minus_one` | +0x232 (1 bytes) | verified | ~111 direct reads |

### Hook sites: The player and the player manager

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0xae640 | 0x528cdd01 | main+0xae380 +0x2c0 | verified | PM allocation: heap alloc of 0x66e8 bytes, ctor 0x287b40, result stored to 0x3561928 at 0xae65c (allocation and store read) |
| main+0x1140e8 | 0x3617fb08 | `Ability::CheckAbility` +0x1d8 | verified | tbz w8,#2 (word 0x3617fb08), w8 = GM+0x90: the single gate to the host-record read for member 0xff; w8 is reloaded at 0x114048 and read by nothing else (listing) |
| main+0x24e488 | 0xb00191a9 |  | likely | (0/1) returns the local actor handle (0x1001/0x1002) (compared by 0x6f7aa0) |
| main+0x261f24 | 0xd503237f |  | verified | player constructor; zeroes +0x1fb0..+0x2190, +0x18a8, +0x18b8 (read in the code) |
| main+0x263160 | 0xd503237f |  | verified | player init: allocates the body from the pool (read in the code) |
| main+0x2645e0 | 0xd503237f |  | likely | player teardown (frees the body) (read in the code) |
| main+0x2743a8 | 0xd503237f |  | verified | SetHeading variant in another actor-class vtable (same code as 0x2e4314) |
| main+0x2765b0 | 0xd503237f |  | verified | (player, vec4* pos, bool body) sets position through the manager entry; a visitor's old position returns within 1 s, so use 0x275760 (live observation plus code) |
| main+0x276818 | 0x7100103f |  | verified | (ch, bit < 5, w2): w2 == 0 sets ch+0x2426 bit, else clears; the stage play start 0xb4240 clears bit 0 together with input lock 4 on PM+0x30 / PM+0x38; callers 0x549d4 0xb29a0 0xb44f4 0xb454c 0xb4580 0xb45fc 0x8076e4 (listing) |
| main+0x276d10 | 0x39404808 |  | verified | changes the player play mode (state at player+0x1ec1 / +0x1ec2); mode ids up to 0x3c, not walk/run/air (state machine at player+0x1eb0 read in the code) |
| main+0x278c90 | 0xd503237f |  | verified | 0x84-byte function with 2 callers (appears in the immediates search about sprint) (call graph) |
| main+0x27d9a4 | 0x5100042a |  | verified | vtable slot 103 (+0x338): (player, id, params, item, ...) validates id 1..1098 then calls 0x27da60 on the action component (read in the code) |
| main+0x27da60 | 0xd503237f |  | verified | player vtable +0x338: starts an action; calls the command handler vf+0x10 with params, item and the action's command work at action+0x48 (handler call with action+0x48 as the work argument; reads the owner at action+0x978) |
| main+0x27e804 | 0x2a0103e8 |  | likely | second action stop/cleanup path next to 0x584ae0 (callers only) |
| main+0x281360 | 0x79400028 |  | verified | (u16 id) actor lookup: kind 1 players only if id low byte <= 4 (PM+0x30..+0x48, slot match vf+0x4a8); kind 2 PM+0x50+i*8 (64); kind 3 PM+0x250 (2); kind 4 PM+0x260 (5) (function body read; bound compare at 0x2813ac) |
| main+0x2813ac | 0x7100113f | main+0x281360 +0x4c | verified | compare of the id low byte with 4: rejects player ids above 4 (the only wall in the lookup for ids) |
| main+0x2814c8 | 0xd503237f |  | verified | returns a local player by member index (online) (getter scan) |
| main+0x2815c4 | 0x11000428 |  | guess | count of players walked by 0x267c4 (called by 0x267c4) |
| main+0x2816b0 | 0x90019708 |  | verified | returns a local player by local slot index; 0x2814c8 by member index (online); the only two returning a local player (getter scan) |
| main+0x2817c4 | 0xd503237f |  | guess | returns a player entry whose +0x10 is read by 0x267c4 (called by 0x267c4) |
| main+0x287b40 | 0xd503237f |  | verified | player-manager constructor; called right after the 0x66e8-byte allocation in 0xae640 (allocation site read) |
| main+0x287d60 | 0xd503237f |  | verified | allocates PM pools and u16 handle arrays (see PlayerMgr notes); memset +0x3f0 (0x6160 B) and +0x6658 (allocation sizes (0xac40\|2<<16 at 0x287d88/0x287d90) read; listing checked in a second tool) |
| main+0x287d88 | 0x52958801 | main+0x287d60 +0x28 | verified | low half of the player pool size 0x2ac40 (4 x 0xab10) (mov w1,#0xac40 then movk #2 lsl 16 at 0x287d90) |
| main+0x287e48 | 0x910d9a69 | main+0x287d60 +0xe8 | verified | address of the 4-entry player handle array PM+0x366 (descriptor cap set at 0x287e54 = 4) (add x9,x19,#0x366) |
| main+0x2887e0 | 0xd503237f |  | verified | per-frame actor update (PM+0x6600 index, round robin mod 0x44: 4 players + 64 creatures); updates kind 4, players PM+0x30..+0x48, kind 3 via 0x26b0f0 (loop read in the static code reading) |
| main+0x289b40 | 0x71000c3f |  | verified | (PM, slot, netIdx, f, local) creates a player from pool *(PM+0x10)+slot*0xab10, id 0x1000\|(netIdx+1); slot >= 4 returns 0 (slot test is a compare with 3; callers 0xb2920 and 0x289700) |
| main+0x28b5e0 | 0xd503237f |  | verified | (PM) creates the second local player (id 0x1002) in PM+0x38 from pool slot 1; requires PM+0x30 set and PM+0x38 empty (only direct caller is GameShare state 4 at 0x11332d0) |
| main+0x28b734 | 0xf9401c08 |  | verified | (PM) -> 0x28b760(PM,1): removes the handle from PM lists, destroys the actor, zeroes PM+0x38 (0x28b8d4..0x28ba08) |
| main+0x28b760 | 0xd503237f |  | verified | (PM, slot) removes the actor handle from PM lists, runs cleanup and zeroes the pointer (0x28b8d4..0x28ba08) |
| main+0x28bcb4 | 0xd503237f |  | verified | (actor,slot,...) stores slot at actor+0x5a39, binds input via 0x2d8508, builds generated look for guest slot, inits per-slot UI (0x28bd1c..0x28bd68; 0x28c314..0x28c350) |
| main+0x28daac | 0xd503237f |  | verified | creates a kind-3 actor from pool PM+0x20 (0x2920 bytes each, 2) (pool arithmetic read) |
| main+0x28dbe4 | 0xd503237f |  | verified | creates a kind-4 actor from pool PM+0x28 (0x2bb0 bytes each, 5) (pool arithmetic read) |
| main+0x28de14 | 0xd503237f |  | verified | 0x52c-byte function that calls the warp helper 0x275760 (caller 0xb3480); virtual calls through slots 0x10, 0x18, 0x150, 0x4a8 (call graph) |
| main+0x29e230 | 0xd503237f |  | verified | SetHeading variant in a third actor-class vtable (same code as 0x2e4314) |
| main+0x2cf4d4 | 0xd503237f |  | verified | (?, ?, x2 = 16-byte user id) walks the players, returns the first whose user id matches (compare loop at 0x2cf578..0x2cf5c8; reached via 0x2cf490 from 0x9c1df8) |
| main+0x2cfc88 | 0xd503237f |  | verified | (actor, out x8): offline or own slot -> copy R+0x13d3a89, else member record R+0x14c2a48 + slot*0xb8 + 0x11; 13 callers (listing: compares the actor's net index with the own member index) |
| main+0x2d6ee0 | 0xd503237f |  | verified | player constructor part: copies tuning0+0x218/+0x21c screen ranges to player+0x5a9c/+0x5aa0 (int to float) (static code reading constructor read) |
| main+0x2d7fcc | 0xd503237f |  | verified | (appearance, true) generates a look from game tables and host-save unlocks; false path loads stored bytes at R+0x250c10 (0x2d7fe4..0x2d8098) |
| main+0x2d81f4 | 0xd503237f |  | verified | applies the chosen look to the actor model (0x28c314..) |
| main+0x2d8d60 | 0xd503237f |  | guess | vtable slot 10: per-frame helper (camera/party links) (read in the code only) |
| main+0x2d9b20 | 0xd503237f |  | likely | local player update; also hosts an is-moving test and calls the optional screen picker 0x2db474 (called out in the body velocity scan and the picker call chain) |
| main+0x2e0700 | 0x39400c48 |  | guess | contains a 16-byte compare with the own UUID (at 0x2e0e04); purpose not read (compare seen in the listing) |
| main+0x2e3e1c | 0xd503237f |  | likely | per-frame position write seen with lr 0x2e3fe4 (it calls 0x281360 which calls the net slot getter) (return-address analysis of a write trap) |
| main+0x2e4084 | 0xd503237f |  | verified | vtable slot 2: returns player+0x20c0, or save alt position when vf 0x1f8 is nonzero (read in the code, one probe) |
| main+0x2e4314 | 0xd503237f |  | verified | vtable slot 42 (+0x150): (player, float); wraps to [-pi,pi], writes +0x2404; same code as 0x2743a8 (read in the code) |
| main+0x2e4420 | 0xd503237f |  | verified | vtable slot 3: returns heading (+0x2404 or save alt heading) (probe) |
| main+0x2f14e0 | 0xd503237f |  | verified | (block, form, go, ..., w5 = motion): the game's writer of the form request block at player+0x3778; takes forms 1..1000 (dropping its form-1 requests in a run kept the form) |
| main+0x2f2058 | 0xd503237f |  | likely | slot 11 helper: compares actor+0x3788 with vt+0x1d0, copies the 0x4b0-byte block at actor+0xad8 aside, re-runs setup 0x28bcb4; 0x2fc918 restores it (static code reading read; only caller slot 11 0x2faca0 (ret 0x2fae9c)) |
| main+0x2f50e8 | 0xd503237f |  | likely | (player, delta, 0, 1, 1) effect + SE; 0x2f9aa0 adds delta to a capped player gauge at R+0x250c50 + player*0x3e0 (+8 or +0xa), cap from abilities 0x66..0x69 (read in the code; gauge meaning guess) |
| main+0x2faca0 | 0xd503237f |  | verified | a player virtual that runs every frame; its call to virtual +0x200 at 0x2face0 (x0 = player) is an every-frame point (inline hook point in runs) |
| main+0x2face0 | 0xd63f0100 | main+0x2faca0 +0x40 | verified | right before the virtual +0x200 call (x0 = player): a per-frame point on the player (used as an every-frame point in runs) |
| main+0x2fbbc8 | 0xd503237f |  | likely | reader of the Waterfall ability (ability 58) (data) |
| main+0x2fc230 | 0xd503237f |  | verified | player vt+0x3a8: warp with facing (0.25 s) used by the arrival placer (vtable slot target) |
| main+0x2fc918 | 0xd503237f |  | likely | memcpy of the saved 0x4b0 block back + mode 0x276d10; only caller 0x2f2058 (ret 0x2f2858) (static code reading read) |
| main+0x593d5c | 0x97ea8e5a | `Player::PlaceBuildTool` +0xc3c | verified | return of the placed notice 0x13596c in the ordinary build placement (callers of 0x13596c: exactly two) |
| main+0x59dba0 | 0xd10093a1 | `Action::FieldAbility1Execute` +0x6e0 | verified | return of the placed notice 0x13596c in field-ability-1 execute; args: scheduler = [[GOT 0x3483000+2904]]+216 (GM+0xd8), w1 object id (u16 at fp-0x24), w2..w4 x y z (s16 fp-8/-6/-4), w5 direction (read) |
| main+0x6f232c | 0x97ff8c12 |  | verified | call of the idle check 0x6d5374 (return 0x6f2330) inside the idle motion (return address of the check) |


### Functions: Movement and bodies

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Body::ControllerSpeedStepOuter` | main+0x6cad44 | verified | call chain from the write watch |
| `Action::JumpAirMotion` | main+0x6daf30 | verified | callers of 0x70bc44 captured at runtime |
| `Action::BuildActionMoveVector` | main+0x6dcc20 | verified | called from the jump motion before the controller add |
| `Action::JumpKeepYResult` | main+0x6dcdf0 | likely | read in the jump motion |
| `Body::ControllerSpeedStep` | main+0x6dfdcc | verified | call chain from the write watch |
| `Body::ZeroControllerSpeed` | main+0x6e0bc0 | verified | gdb write watch |
| `Body::ControllerAddMove` | main+0x70bc44 | verified | found by a write trap on controller+0xf0; scaling x1.x/z here changed run-jump distance in runs |
| `Movement::ControllerSync` | main+0x713d4c | verified | write trap plus static code reading code |
| `Movement::PlayerMovementUpdate` | main+0x714628 | verified | caller of the step setter seen in a runtime write trap |
| `Body::MovementTickCaller` | main+0x718680 | verified | call chain from the write watch |
| `Player::RequestMotionPack` | main+0x8d20a0 | verified | live |
| `Body::CopyPositionToController` | main+0x9df7c8 | verified | found by a write trap on controller+0xf0 |
| `Body::WriteControllerAirPositionC` | main+0x9df7dc | likely | seen as a link register in the write trap |
| `Body::WriteControllerAirPositionB` | main+0x9df820 | likely | seen as a link register in the write trap |
| `Body::GetControllerAirPosition` | main+0x9df830 | verified | read path used by the air motion |

### Globals: Movement and bodies

| Name | At | Sure | Evidence |
|---|---|---|---|
| `BodyVtable` | main+0x322ef78 | verified | vtable dump and ctor 0x248640 |
| `MovementComponentVtable` | main+0x3287178 | likely | seen at the component in the movement update |
| `BodyPool` | main+0x3561770 | verified | ctor 0x2488c0 builds bodies with 0x248640; seen in 0x263160 and 0x997860 |
| `MovementComponents` | main+0x356a778 | verified | all peeks in the creature-form runs |

### Fields: Movement and bodies

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Body.impulse` | +0x10 (16 bytes) | verified | static code reading scan of every body writer |
| `Body.movement_step` | +0x30 (16 bytes) | verified | 4221 write hits in a capture; 9 jumps |
| `Body.velocity` | +0x40 (16 bytes) | likely | readers 0x277424, 0x2ed280, 0x31347c, 0x2d9b20; write trace |
| `Body.position` | +0x70 (16 bytes) | verified | static code reading scan |
| `Body.prev_position` | +0x80 (16 bytes) | verified | SetPosition writes both |
| `Body.flags` | +0xb8 (2 bytes) | verified | per-frame capture of 9 jumps |
| `Body.owner_actor` | +0xc0 (8 bytes) | verified | 0x263160 |
| `Body.pool_index` | +0xc8 (1 bytes) | verified | 0x263160 |
| `MoveController.ground_speed` | +0x8 (4 bytes) | verified | peeks in runs and a write watch |
| `MoveController.rise_speed` | +0xc (4 bytes) | verified | set to 7/-7 to fly in a creature form |
| `MoveController.target_position` | +0x20 (16 bytes) | verified | movement update read in the code and dumps |
| `MoveController.air_position` | +0xf0 (16 bytes) | verified | write trap |
| `MovementController.position` | +0x20 (16 bytes) | verified | write trap and static code reading getter |
| `MovementController.air_move_accum` | +0xf0 (16 bytes) | verified | runtime plus static code reading code |
| `Player.body` | +0x18a8 (8 bytes) | verified | loaded by every function touching body fields |
| `Player.impulse_lock_timer` | +0x190c (4 bytes) | verified | read in 0x2f6dbc |
| `Player.physics_push_active` | +0x2431 (1 bytes) | likely | 0x2f6dbc, 0x265780 |

### Hook sites: Movement and bodies

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x233bc0 | 0x1e202008 |  | verified | sin/cos of an angle; used to turn the jump move vector by the facing (angle from [x20+0x50 or +0x18]+100) (call in the jump motion) |
| main+0x248640 | 0x900191e8 |  | verified | body pool entry constructor (0xd0-byte entries of the pool at 0x3561770) (constructor of the pool object) |
| main+0x2488c0 | 0xd503237f |  | verified | body pool manager ctor; builds 75 bodies via 0x248640 (read in the code) |
| main+0x24a540 | 0xd503237f |  | likely | register a body in the pool list (read in the code) |
| main+0x24a880 | 0x79401028 |  | likely | unregister a body from the pool list (read in the code) |
| main+0x24bdd8 | 0xb4008bc0 |  | likely | body pool push solver: separates actors; does not look like terrain collision (read statically) |
| main+0x275760 | 0xd503237f |  | verified | warp helper (character, &position, 0, 1, 1, 1, 0, 0, stack 0); the supported way to move a character (writing position fields directly is unreliable) (used on a visitor in six of six live runs after the game re-places the character) |
| main+0x2764f8 | 0xf94c5408 |  | verified | reset helper that uses 0x276520 to zero the step (read in the code) |
| main+0x276520 | 0xf94c5408 |  | verified | zeroes the movement step from the zero vector at 0x28bc6d0; 0x2764f8 resets with it; called from 0x714628 when movement is suspended (read in the code) |
| main+0x277424 | 0xd503237f |  | likely | one of the 'is moving' tests: body velocity x*x + z*z >= 0.01 (reads body+0x40/+0x48) |
| main+0x2778cc | 0xf94c5408 |  | verified | (character, step): stores the per-frame displacement into body+0x30; the movement update calls it, the character then moves by it (seen in scripted jump captures; the step is rebuilt from the movement controller each frame) |
| main+0x2f0d4c | 0xd503237f |  | verified | body reset (teleport): zeroes the velocity at body+0x40 (reset path of the body fields) |
| main+0x2f6dbc | 0xd503237f |  | verified | vtable slot 98 (+0x310): (player, vec4*) if timer +0x190c <= 0 and +0x2431 != 0 writes body +0x10 and sets +0x245e bit2 (read in the code; callers 0xb50a0 and 0x12dbb8 found by a virtual-call scan) |
| main+0x308d40 | 0x39535028 |  | likely | vehicle/ride speed update: multi-seat, 6 riders, speeds from tuning +0x568..+0x58c (read in the code) |
| main+0x6db9c4 | 0x910083e1 | `Action::JumpAirMotion` +0xa94 | verified | just before the steering call: only the steering move is visible here; scaling it did not change jump distance (no effect in runs) |
| main+0x6db9d0 | 0xd63f0100 | `Action::JumpAirMotion` +0xaa0 | verified | steering call of controller vf+0x40 (return 0x6db9d4); about 0 when going straight (x0 = action id, x1 = sp+32 from 0x6dcc20) |
| main+0x6dbb78 | 0x79406b68 | `Action::JumpAirMotion` +0xc48 | verified | vertical move call of the jump: 13.62, 12.72, ... -0.90 per frame (logged at runtime) |
| main+0x6dbbb8 | 0xf9400a80 | `Action::JumpAirMotion` +0xc88 | likely | third move call: 0 for a standing jump, probably the horizontal 5.83 per frame in moving jumps (caller of the scaled call not logged) |
| main+0x707f78 | 0xd503237f |  | verified | air motion (airborne only): x19 = controller, x20 = air move object; vector scaled by per-player factor, rotated by controller angles, added to controller pos (runtime write trap, static code reading and static code reading code; the notes call it a function start but it is mid-function in the image) |
| main+0x708008 | 0xa9402009 |  | verified | air motion flag-bit2 branch: controller+0x20 = controller+0xf0 (runtime captures) |
| main+0x7080e0 | 0xf0016bc8 |  | verified | scales the local move vector at sp+16 of the air motion; no effect on the player's air speed (tried at runtime) |
| main+0x70b440 | 0xb900e67f |  | likely | another rare writer of controller+0xf0 (seen in the write trap) |
| main+0x713ee4 | 0xf9400268 | `Movement::ControllerSync` +0x198 | verified | call that copies the character position into controller+0xf0 via 0x9df7c8 (every frame) (seen as the per-frame writer of controller+0xf0) |
| main+0x714024 | 0xd63f0100 | `Movement::ControllerSync` +0x2d8 | verified | ground branch of the controller sync only; not reached in the air (scaling here had no effect on jump distance) |
| main+0x714094 | 0xf9400268 | `Movement::ControllerSync` +0x348 | verified | air branch: also sets controller+0x20 = GetPosition, no local move vector (read in the code of the air branch) |
| main+0x714aac | 0x14000003 | `Movement::PlayerMovementUpdate` +0x484 | verified | call of SetMovementStep (new position minus current position becomes the step) (return address of the step writes in a capture) |


### Functions: Items and drops

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Item::IsItemEdible` | main+0x3a620 | verified | disassembly |
| `Contents::ActGiveItemBEA` | main+0x12c734 | verified | instruction read at 0x12c760..0x12c76c and 0x12c7c0/0x12c868 |
| `Items::GiveRewardListItem` | main+0x3bcbc0 | verified | caller table |
| `Target::PlacementDescriptorTest` | main+0x3fde94 | verified | read in the code |
| `Item::PlacementHeightModeGate` | main+0x40e754 | verified | mapped statically |
| `Item::AdjustPartsRotationFootprint` | main+0x40e984 | verified | read in the code |
| `Item::NormalizeSelectedCell` | main+0x40eb60 | verified | read in the code |
| `Script::CmdGiveItem` | main+0x43aadc | verified | cited from an earlier note |
| `Event::SceneEndRewardItems` | main+0x4b27e0 | verified | read via pseudocode tool; bag-add names likely |
| `Action::HeldItemActionStep` | main+0x584ae0 | verified | disassembly 0x5853a0..0x585428 |
| `Action::HeldItemCommandCtor` | main+0x588d20 | verified | disassembly 0x588e44..0x588e58 |
| `Target::PlacementCommandUpdate` | main+0x589580 | verified | consumer read; registration wrappers 0x59304c / 0x5a5254 |
| `Target::ValidatePlacement` | main+0x58b100 | verified | static code reading prologue reads arg 9 at FP+96 = entrySP; status 3 is terminal |
| `Item::ItemToPartsId` | main+0x58cce0 | verified | read in the code |
| `Target::PartsFootprintQueryCaller` | main+0x58fb38 | verified | call from 0x3fdadc |
| `Action::HeldItemFeedExecute` | main+0x597820 | verified | disassembly 0x597840..0x597a6c |
| `Item::IsItemCategory` | main+0x616630 | verified | read in full |
| `Item::GetItemText` | main+0x6691d0 | verified | item table = +0x10+0x638 of [0x35618f0]; item ids 1..0x11f7 |
| `Drops::RequestDropItem` | main+0x74f7a0 | likely | used by 0x12c734 for overflow |
| `Terrain::PlacementValidatorHelper` | main+0x7a2aa0 | likely | call relation |
| `Drops::ExpandRewardSet` | main+0x7ab320 | verified | static code reading |
| `Drops::ObtainRoutine` | main+0x9c1df8 | verified | static code reading; many callers incl. 0x12e560 0x136714 0x17f818 0x1b8540 0x1f09bc 0x21d79c 0x21eb58 0x42cd5c 0x42f0fc 0x549d8c 0x54a97c 0x5868c0 0x796228 0x796854 0x7ab320 0x97fe10 |
| `Item::GetPartsPlacementClass` | main+0x9c2980 | verified | proven in static code reading code |
| `Item::BuildItemStack` | main+0x9ca7b0 | verified | static code reading |
| `Item::GetItemNameText` | main+0xa34e1c | verified | name bank at registry +0x10+0x1de0 while table count >= 0x3bd; counted forms embed an icon tag |
| `Item::GetItemNameGrammar` | main+0xa34edc | verified | read in the code |
| `Item::GetItemTerrainId` | main+0xa3daa8 | verified | static code reading helpers |
| `Item::GetItemPartsId` | main+0xa3dadc | verified | static code reading helpers |
| `Item::GetItemCategory` | main+0xabbd90 | verified | read statically |
| `Ui::UiItemVectorMerge99` | main+0xefa740 | verified | stacks over 99 count as full and capacity can go negative; the screen using this vector is unknown |
| `Ui::UiItemVectorCapacity99` | main+0xefb520 | verified | sibling of 0xefa740 |

### Globals: Items and drops

| Name | At | Sure | Evidence |
|---|---|---|---|
| `ItemCategoryTable` | main+0x283b44c | likely | read |
| `HeldItemFeedVtable` | main+0x325a5f8 | verified | slot table |
| `ImportantItemTableFill` | main+0x3484c30 | verified | static read |

### Fields: Items and drops

| Name | At | Sure | Evidence |
|---|---|---|---|
| `DropEntry.serial` | +0xa0 (4 bytes) | likely | drop manager census |
| `DropEntry.index` | +0xc4 (2 bytes) | likely | drop manager census |
| `DropEntry.list` | +0xc6 (1 bytes) | likely | drop manager census |
| `DropEntry.claim` | +0xc7 (1 bytes) | likely | 0x3fb9e0 path |
| `GameMgr.drop_manager` | +0xb8 (8 bytes) | verified | used by the pickup and spawn code |
| `Item.category_like` | +0x14 (2 bytes) | likely | static read |
| `Item.use_action_id` | +0x1e (2 bytes) | likely | 0x2ed280 |
| `Item.name_id` | +0x22 (2 bytes) | verified | read by 0x6691d0 |
| `Item.kind` | +0x3a (1 bytes) | verified | direct verification in 0xa3daa8/0xa3dadc |
| `ItemRecord.stack_like` | +0x8 (2 bytes) | guess | value histogram only |
| `ItemRecord.category_like` | +0x14 (2 bytes) | guess | value histogram only |
| `ItemRecord.name_id` | +0x22 (2 bytes) | verified | corrected by the crafting notes |
| `ItemRecord.kind` | +0x3a (1 bytes) | verified | distribution counted over all items |
| `ItemSlot.packed_item` | +0x8 (4 bytes) | verified | copy code reads the fields one by one |
| `ItemSlot.count` | +0xc (1 bytes) | verified | read in the copy code |
| `Save.cloud_honey_item_history` | +0xfd8564 (10 bytes) | verified | families study |
| `WorldItem.item_id` | +0x90 (2 bytes) | verified | 0x93f7c0 / 0x94016c |

### Hook sites: Items and drops

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x8fba0 | 0xaa1503e0 | main+0x8f960 +0x240 | likely | a site inside 0x8f960 (earlier notes listed it as a function; pickup code) (function-start table) |
| main+0x1aadfc | 0xd503237f |  | verified | pick-up / placement check; messages in text bank 5123: 0x106 (something in the way), 0x107 (an event is happening), 0x12d (another participant's); block at 0x1ab154 runs for a non-visitor (disassembly and text ids) |
| main+0x2047b4 | 0x7101fcbf |  | verified | (world, index, itemid, itemDescriptor, x, y, z, option, option) -> error code: height > 127 = 1, invalid item/tables = 12, same id+variant can = 9 (read in the validators) |
| main+0x204a60 | 0xd503237f |  | verified | shared placement validator, 0 = accepted: loops footprint cells requiring 0x203c48 passable or special overlap (read in the validators) |
| main+0x208960 | 0xd503237f |  | likely | terrain placement world mutation; final shared placement checks (with 0x209c00) (call from 0x58d220; bodies not investigated) |
| main+0x209c00 | 0xb4001001 |  | guess | final shared placement check / error conversion (second), delegated from 0x204a60 (role guessed from the call site) |
| main+0x227398 | 0xd503237f |  | verified | case of the reply switch 0x226280 (call at 0x22636c): 0x2e4970(*(PM+0x30), &stack, &res, 1, 1) then, when stored, 0x4628e0(0, &stack, -1, 0, -1, 0, -1) (static code reading; the game's own pattern for giving an item with the message) |
| main+0x227800 | 0xd00199c8 |  | likely | case of 0x226280 (call at 0x226394): plays player animation vt+0x338(0x34d), adds with 0x2e4ea4 or 0x2e4970 by request flag bit 4, calls 0x4628e0(0, &stack, 0x9a, 0, -1, 1, -1) only when part did not fit (likely the sent-elsewhere variant) (static code reading) |
| main+0x24e020 | 0xd503237f |  | verified | actor overlap check used by the placement validator (named in the validator) |
| main+0x2a7c88 | 0xd503237f |  | verified | one of nine functions that read the max-stack row inline instead of calling 0x2a7f0c (entity inventory merge, bag capacity checks, native swap, store insertion) |
| main+0x2e4970 | 0xd503237f |  | verified | wrapper of 0x2e49c0: w5 = 0, w6 = -1, w7 = 0 (no message, no notice); ret 0x2e499c; ~40 call sites (call-site scan) |
| main+0x2e49c0 | 0xd503237f |  | verified | (player, stack, &res, w3..w7) the real funnel for an item entering a bag: item = u16[stack+8] & 0x1fff; w7 bit0 = post kind-10 notice 0x135b7c (11 direct callers + wrappers 0x2e4970 / 0x2e4ea4 / 0x2e4ed8) |
| main+0x2e4ea4 | 0xd503237f |  | verified | (player, stack*, res*, w3, w4) = 0x2e49c0(.., w5 = 1, -1, w7 = 1, 0); the pickup path; returns 1 unless (w4 and res+8 != 0) (static code reading; first-get hints are likely) |
| main+0x2e4ed8 | 0xd503237f |  | verified | wrapper of 0x2e49c0 with w7 = 1; ret 0x2e4ef4 (call-site scan) |
| main+0x2e5538 | 0xd503237f |  | guess | (item, 1) run by the host apply 0x21b3e0 on stage 0x11 for the entry's items (+0x60, +0x64, +0x68 ...) (site read; meaning of the function not known) |
| main+0x2e5fc0 | 0xd503237f |  | likely | item history after a store; may also learn a recipe (id 0x8d) (static code reading) |
| main+0x2e6ba0 | 0xd503237f |  | verified | stores a stack into the bag chosen by 0x2e70e0 (player index byte player+0x5a39) (callers of 0x2e70e0) |
| main+0x2e8754 | 0xd503237f |  | likely | bag take (stack): -> 0x2e885c (selects the online or offline bag from *(player+0x5a39)) -> 0x5b5114 which subtracts the count; 20 callers, none in the contents, quest, event-command or talk ranges (read the subtraction in 0x5b5114; caller list) |
| main+0x2ed280 | 0xd503237f |  | verified | use the held item; refuses while the body is moving (body velocity x*x + z*z >= 0.01) (loads body+0x40/+0x48 and branches to the refuse path) |
| main+0x58c0b4 | 0xb9000119 | `Target::ValidatePlacement` +0xfb4 | verified | the native nonzero validation error is stored to the error output here, before the compare at 0x58c0f0 (asm 0x58c0b0..0x58c124) |
| main+0x58c0f0 | 0x71002f3f | `Target::ValidatePlacement` +0xff0 | verified | nonzero-error branch: native compares 11, 3, 1 and goes to 0x58c108 (aux = 0, w0 = 3, epilogue 0x58b700); setting w25 = 1 here makes the failure terminal (success (w25 == 0) branches to 0x58c0d8 before this site) |
| main+0x58c16c | 0x97f5560d | `Target::ValidatePlacement` +0x106c | verified | the validator's internal facing re-query after a failed validation (can validate a different cell and succeed) (read in the code) |
| main+0xa34f94 | 0xd503237f |  | verified | (desc_id): description bank (registry +0x1dd8), LINKDATA table 4636..table 4644 (read in the code) |


### Functions: The bag (inventory)

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Bag::BagSlotSerialize` | main+0x43ec | verified | 0x43ec..0x44e4 |
| `Stage::StageLoadBagStep` | main+0xb1c78 | verified | chain |
| `Bag::GetBagRestoredFlag` | main+0x4851dc | likely | body read and table search |
| `Session::JoinSyncBagPiece` | main+0x5727c0 | verified | static code reading; capstone 0x570bfc..0x570cec; corrects an earlier note that join sync fills no bag |
| `Bag::PreSaveCopyMemberBags` | main+0x5af6a0 | verified | static code reading; corrects the 'local player only' reading |
| `Bag::PreSavePackContainers` | main+0x5afd20 | verified | capstone |
| `Bag::ClearOnlineBagOnStageLoad` | main+0x5afee0 | verified | only caller is the end of the loader state 4 body 0xb12a0 |
| `Bag::RecoverFlaggedBagEntry` | main+0x5aff8c | verified | stage loader chain |
| `Bag::StageLoadBagRecovery` | main+0x5affe0 | verified | called via 0x5aff8c from 0xb1c78 from the loader; branches read |
| `Bag::BagHolderCtor` | main+0x5b05e0 | verified | read ctor writes at +0, +8, +0xc only |
| `Bag::BagHolderReset` | main+0x5b08a0 | verified | callers 0x5aee3c and 0x5af508 |
| `Bag::RestoreOwnStoredBag` | main+0x5b0a60 | verified | only caller is the stage-load recovery 0x5affe0 |
| `Bag::GameShareGuestBagEnd` | main+0x5b0d60 | verified | single caller in the share machine at 0x1133b64 (state 8) |
| `Bag::GuestBagStart` | main+0x5b0e00 | verified | 0x5b0e00..0x5b0e58, called at 0x11332a4 |
| `Bag::GuestBagSource` | main+0x5b0e5c | verified | called at 0x5b0d9c |
| `Bag::StoreStackInBag` | main+0x5b4520 | verified | called by 0x2e70e0 |
| `Bag::BagToStorageTransfer` | main+0x5bbe20 | verified | 0x5bbe6c..0x5bc394; caller clears the bag afterwards |
| `Bag::HostAddItemToMemberCopy` | main+0x5bc67c | verified | calls at 0x222bcc / 0x222c14 |
| `Bag::GetMemberBagMirror` | main+0x5bc840 | verified | static code reading and static code reading |
| `Bag::MirrorOpC960` | main+0x5bc960 | likely | callers counted |
| `Bag::MirrorTake` | main+0x5bcaac | likely | callers counted |
| `Bag::MirrorTakeFromSlot` | main+0x5bcbe4 | likely | call shape only |
| `Bag::MirrorOpCE04` | main+0x5bce04 | likely | call shape only |
| `Bag::FillMemberBagMirrorFromTable` | main+0x5bcf40 | verified | capstone 0x5bcf40..0x5bd140; S count at S+0xa3c8, entries 0x830 B from S+0xa3d0 |
| `Bag::FindUserHistoryEntry` | main+0x5c23ec | verified | called by the join bag piece |
| `Bag::ReplacePerUserBag` | main+0x5c2fc0 | likely | named as the table replacer in the notes |
| `Bag::LoadMemberContainers` | main+0x5c3400 | likely | capstone |
| `Bag::StoreLeavingMemberBag` | main+0x6027c0 | verified | capstone 0x535e00..0x535e54 |
| `Bag::CountBagItemsByPredicate` | main+0x6161e0 | verified | read |
| `Bag::IsTransferAllAvailable` | main+0xa8e284 | verified | read statically |
| `Bag::GetInventoryArray` | main+0xe6dc2c | verified | read statically |
| `Bag::CommitTempBagToLive` | main+0xe707c0 | verified | write traps caught it on placement and screen close |
| `Bag::TransferSpecialBagSlots` | main+0xe8db80 | verified | read in the code |
| `Bag::GetScreenPanel` | main+0xfed634 | verified | read statically |
| `Bag::BagScreenCtor` | main+0xfed834 | verified | static read |
| `Bag::BagScreenSetState` | main+0xfeec2c | verified | read statically |
| `Bag::BagScreenFrame` | main+0xfeee78 | verified | read statically; also runs for container screens |
| `Bag::BagScreenRegisterActions` | main+0xfef76c | verified | read statically |
| `Bag::RefreshBagScreenPanels` | main+0xff12e8 | verified | calling it from a per-frame hook showed a new order the same frame |
| `Bag::CommitBagScreenEdits` | main+0xff3be8 | verified | stack seen: 0xff3cc0 <- 0xff37d8 <- 0xff4968 <- 0xff9014 |
| `Bag::CanMergeStacks` | main+0xff41cc | verified | read statically |

### Globals: The bag (inventory)

| Name | At | Sure | Evidence |
|---|---|---|---|
| `BagCapacityTable` | main+0x280bbe8 | verified | bytes 14 1e 3c 5a 78 read; tests in 0x5bc8c8 and the join writer |
| `BagSlotVtable` | main+0x322c1d8 | verified | read in the holder ctor |
| `BagScreenVtable` | main+0x333ba60 | verified | the object holds vtable+0x10 = 0x333ba70 to recognise it; same object for the container screen |
| `HeldItemRecord` | main+0x3684310 | verified | box slots index the whole slice (20*page+cell); kinds: bag 0, nested bag 4, box 1 |
| `BagTempCopy` | main+0x3684340 | verified | seen in a live run |
| `InventoryTempCopyFlag` | main+0x36bbfd8 | verified | seen in a live run; sorting is only safe when it is 0 |

### Fields: The bag (inventory)

| Name | At | Sure | Evidence |
|---|---|---|---|
| `BagScreen.player_helper` | +0x30 (8 bytes) | verified | static read |
| `BagScreen.input_manager` | +0x78 (8 bytes) | verified | read statically |
| `BagScreen.list` | +0x80 (8 bytes) | verified | static read |
| `BagScreen.mode` | +0x146 (1 bytes) | verified | read statically |
| `BagScreen.container_type` | +0x148 (1 bytes) | verified | used by 0x2ee4bc / 0x5b1c84 |
| `BagScreen.container_id` | +0x154 (2 bytes) | verified | read statically |
| `BagScreen.state` | +0x160 (1 bytes) | verified | read statically |
| `BagScreen.container_kind` | +0x168 (1 bytes) | verified | read statically |
| `BagScreen.cursor_panel_kind` | +0x169 (1 bytes) | verified | read statically |
| `BagScreen.last_action` | +0x176 (2 bytes) | verified | read statically |
| `BagScreen.scroll_offsets` | +0x180 (16 bytes) | verified | read in the refresh 0xff12e8 |
| `BagScreen.flags` | +0x1a0 (4 bytes) | verified | read statically |
| `InventorySlot.item_word` | +0x8 (4 bytes) | verified | probe diffs |
| `InventorySlot.count` | +0xc (1 bytes) | verified | probe diffs |
| `Save.user_bag_table` | +0x6bee48 (20800 bytes) | verified | 0x5bcf40 and 0x5af6a0 bodies |
| `Save.item_seen_bitset` | +0xfe85a6 (1 bytes) | likely | set by the mirror add on stage 0x11 |
| `Save.bag_holder` | +0x13d4920 (8 bytes) | verified | serializer and selector reads |
| `Save.bag_online` | +0x13d4930 (2080 bytes) | verified | selector reads |
| `Save.bag_offline` | +0x13d5150 (2080 bytes) | verified | selected when not a Link Play visitor / not player 2 / not stage 0x11 |
| `Save.bag_use_slot_p1` | +0x13e0990 (2 bytes) | verified | writer scan |
| `Save.bag_use_slot_p2` | +0x13e0992 (2 bytes) | verified | read |
| `Save.bag_common_flags` | +0x13e0994 (1 bytes) | verified | three bit-1 writers plus the serializer |
| `Save.bag_mirror` | +0x17154a8 (8320 bytes) | verified | loops in the join writer and the mirror ops |
| `Save.member_bag_mirror_valid` | +0x1718428 (4 bytes) | verified | setter 0x5bcf40, readers 0x5af6a0 and 0x6027c0 |
| `Save.bag_mirror_stored` | +0x171842c (4 bytes) | verified | read |
| `Save.bag_applied_flag` | +0x1718430 (1 bytes) | verified | writers read |

### Hook sites: The bag (inventory)

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0xb6ed4 | 0x9413e6df |  | verified | forced full transition resets the live holder here (0xb6ed4) |
| main+0x21dc00 | 0xd503237f |  | likely | host request handler (record coords at +0x258, placed object found with 0x538f60, recipe check 0x2ee4bc kind 0x16/0x17): reads 130 (u32 item, u8 count) from the request into sp+0x25a0 (0x21dd8c..0x21ddf4), consumes the recipe items, copies the 130 slots into the mirror (0x21e5e8..0x21e618) and replies with all slots (+0x3bc = 0xf2, 0x21e52c..0x21e584) sent with 0x1ad7854 to rec+0x3b0 (capstone 0x21dc00..0x21e618;... |
| main+0x21eb58 | 0xd503237f |  | likely | host request handler taking items out of the member mirror; refuses on a short slot; also calls 0x9c1df8 (read) |
| main+0x22a118 | 0xb4000660 | main+0x22a0e0 +0x38 | verified | cbz x0 (word 0xb4000660) after bl 0x2ecc04 in the kind 0x19 (container release) refusal: rewrites the bag from the record's counted object +0x3b0; on ok it returns at once; null path 0x22a1e4 (read from the image) |
| main+0x2e70e0 | 0xd503237f |  | verified | second bag selector with the same rule as 0x2ecc04 (static read; same online/offline decision) |
| main+0x2e8dc4 | 0xd503237f |  | verified | live count path; capacity from 0x113f10(id,0xff) even for player 2 (0x2e8dc4..0x2e8e68) |
| main+0x2ec198 | 0xd503237f |  | verified | (player, w1 0..9) sets the current-use slot to 0x78+w1, else 0xffff (writer scan) |
| main+0x2ec218 | 0x39402828 |  | verified | (player, rec +4 index, +0xb kind-4 flag) sets the current-use slot (writer scan) |
| main+0x2ec2ec | 0xd503237f |  | verified | (H, slot) selected-item index: H+0xc072 for the guest (0x168e4), H+0xc070 otherwise; 0xffff = unset (0x2ec310..0x2ec424) |
| main+0x2ecc04 | 0xd503237f |  | verified | bag selector used by every refusal path that rewrites the whole bag: cbz x0 (null = quiet return) then copies a 130-slot item list into the bag; exactly seven bl sites in the reply code (scan of every bl 0x2ecc04 in the static code reading) |
| main+0x2eccc0 | 0x941b32cc | main+0x2ecc04 +0xbc | verified | bl 0x9b97f0; bl 0x376c4; tbnz: the town-type answer is overwritten by IsVisitor before use (dead test); 66 bag selectors share the shape (verified at this site, other selectors by listing shape) |
| main+0x4851e0 | 0x52908609 |  | likely | getter of Save+0x1718430 (joiner's bag was taken from S) (scan) |
| main+0x5b0084 | 0x36080308 | `Bag::StageLoadBagRecovery` +0xa4 | verified | narrow branch that selects the flagged-bag recovery path (exit at 0x5b00e4) (tbz on the holder bit) |
| main+0x5b00a0 | 0x9400036f | `Bag::StageLoadBagRecovery` +0xc0 | verified | with T=0 and bit 1 set: runs the guest-bag-to-storage transfer on the online bag, then clears the bag and the bit in memory (0x5b0070..0x5b00e0) |
| main+0x11332a4 | 0x97d1f6d7 | `Session::GameShareState4` +0x30 | verified | GameShare state 4 calls GuestBagStart 0x5b0e00(H) before runtime data seeding (0x5bb4e0) and creating player 2 (0x113329c..0x11332d0) |
| main+0x1133b64 | 0x97d1f47f | `Session::GameShareState8` +0x154 | verified | GameShare state 8 calls the in-memory bag transfer/reset 0x5b0d60(H) (0x1133b64 -> 0x5b0d60) |


### Functions: Shop and money

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Shop::ApplyShopRecord` | main+0x57dda0 | verified | static code reading |
| `Shop::GetShopLineupBit` | main+0x5bdb4c | verified | read at 0x5bdb4c |
| `Shop::IsShopBoughtBit` | main+0x5bdbc8 | verified | reader named in the purchase record layout |
| `Shop::WriteShopEntry` | main+0x5bdc5c | verified | read statically |
| `Shop::RefillShopRecord` | main+0x5bdcd4 | verified | read in the static code reading code |
| `Save::RebaseCloudShopStock` | main+0x608060 | verified | pseudocode read |
| `Shop::GuestHistoryGet` | main+0x608654 | verified | static code reading |
| `Shop::GuestHistorySet` | main+0x608920 | verified | static code reading |
| `Shop::RefreshAreaRecords` | main+0x62f62c | verified | static code reading |
| `Shop::LoadOpenAreaBytes` | main+0x62f7e0 | verified | static code reading: only writer of that array |
| `Shop::ShopHostSweep` | main+0x630460 | verified | static code reading; called from 0x631020 on every CM update |
| `Shop::ShopMirrorListedBit` | main+0x630a34 | verified | called by the row-state function for bit-1 rows on a visitor |
| `Shop::IsShopEntryListed` | main+0x630a60 | verified | static code reading |
| `Shop::ShopConditionMet` | main+0x630c24 | verified | static code reading |
| `Shop::IsAreaOpen` | main+0x630fb0 | verified | static code reading code and listing; byte writer only 0x62f7e0 |
| `Shop::ShopRestock` | main+0x632380 | verified | read (rest not walked) |
| `Shop::BuildShopRecord` | main+0x637988 | verified | static code reading of the builder; rows with area outside 1..31 stop after item info |
| `Shop::FillItemInfo` | main+0x637fb4 | guess | call only |
| `Shop::EvalShopCondition` | main+0x6382e0 | verified | static code reading |
| `Shop::SetShopStockMirror` | main+0x638414 | verified | static code reading |
| `Shop::GetShopRowItem` | main+0x63e3b8 | verified | listing |
| `Money::SetCoins` | main+0x645ebc | verified | read in the code; callers |
| `Money::SpendLifeCoins` | main+0x645ee8 | verified | 0x645ebc..0x645f00 |
| `Shop::GetShopStock` | main+0x646864 | verified | asm |
| `Shop::SetShopStock` | main+0x646ae8 | verified | asm |
| `Shop::IsWorldPlacedItem` | main+0x787b80 | verified | callers 0xe889f8, 0xe88ec8, 0xe8907c, 0xe89134 |
| `Item::BuildPlacementTarget` | main+0x788b50 | likely | called by 0x78b740 with those arguments |
| `Item::PlaceKitNextToPlayer` | main+0x78b740 | verified | static read: cell from 0x84f64, 0x788b50 builds the target, 0x2041bc tests it once, only a 0 result reaches the placement 0x12f334 |
| `Shop::StandBuyTransaction` | main+0x7d27e0 | verified | static code reading code read |
| `Item::ResolveItemVariant` | main+0x9c02e0 | verified | static code reading |
| `Item::ResolveStandEntryItem` | main+0xa9577c | verified | static code reading code read |
| `Ui::AnyChallengeListed` | main+0xe52e8c | verified | call sites of 0x630fb0 |
| `Ui::ChallengePaneWorker` | main+0xe53500 | verified | call sites |
| `Ui::ChallengePaneBuilder` | main+0xe560e0 | verified | call sites |
| `Shop::ShopRowDisplay` | main+0xe85960 | verified | listing |
| `Shop::GetShopRowState` | main+0xe85d70 | verified | listing |
| `Shop::IsShopRowListed` | main+0xe86494 | verified | static code reading function read in order |
| `Shop::ShopStockLeftCheck` | main+0xe86770 | verified | listing |
| `Shop::IsOfflineOnlyRow` | main+0xe87260 | verified | data + listing |
| `Shop::ListLockedShopRow` | main+0xe87424 | verified | listing |
| `Shop::GetShopSoldOutCount` | main+0xe88320 | verified | listing |
| `Shop::ShopAllowedForRole` | main+0xe88524 | verified | capstone 0xe88528..0xe8855c |
| `Shop::CheckBuyCount` | main+0xe88568 | verified | static code reading |
| `Shop::BuyShopEntry` | main+0xe88868 | verified | static code reading |
| `Shop::GrantPurchase` | main+0xe889f8 | verified | static code reading |
| `Shop::PlaceKitForEntry` | main+0xe88ec8 | verified | listing |
| `Shop::IsShopEntryExempt` | main+0xe89134 | verified | capstone, later census read |
| `Shop::VisitorShopAccess` | main+0xe8d428 | verified | static code reading |
| `Shop::StandItemTradeStep` | main+0xef83c0 | verified | static code reading code read |
| `Shop::StandApplyLocal` | main+0xefb1e0 | verified | static code reading code read |
| `Shop::BuildStandTradeRequest` | main+0xefb380 | verified | static code reading code read |
| `Shop::ListScreen110Ctor` | main+0xf01ec4 | verified | class table |
| `Shop::ListScreen111Ctor` | main+0xf0c628 | verified | class table |
| `Shop::ShopOtherPaneFill` | main+0xf0c940 | likely | read statically |
| `Shop::ShopScreenCtor` | main+0xf12c30 | verified | read statically |
| `Shop::ShopScreenSetup` | main+0xf12cf0 | verified | class slot notes |
| `Shop::ShopScreenOpen` | main+0xf13040 | verified | vtable |
| `Shop::IsShopEntryLocked` | main+0xf132c0 | verified | capstone 0xf132f0..0xf13368 (0xf1330c..0xf13364) |
| `Shop::ShopScreenFrame` | main+0xf1498c | verified | vtable read |
| `Shop::ShopBuyHandler` | main+0xf154a0 | verified | read statically |
| `Shop::ReportPurchase` | main+0x1136b64 | likely | read |

### Globals: Shop and money

| Name | At | Sure | Evidence |
|---|---|---|---|
| `ShopItemEventTable` | main+0x283e9d4 | likely | read |
| `ListScreen110Vtable` | main+0x3335ae0 | verified | class table |
| `ListScreen111Vtable` | main+0x3335f60 | verified | class table |
| `ShopOtherPaneVtable` | main+0x3335f70 | verified | read statically |
| `ShopScreenVtable` | main+0x33361a0 | verified | read statically |
| `ShopConditionFnTable` | main+0x3484e48 | verified | read in 0x6382e0 / 0x630c24 |

### Fields: Shop and money

| Name | At | Sure | Evidence |
|---|---|---|---|
| `ChallengeShopMgr.entry_item_info` | +0x5478 (16 bytes) | verified | 0x57dda0 writes, 0x637988 reads |
| `ChallengeShopMgr.entry_lineup_slot_word` | +0x5488 (4 bytes) | verified | 0x57dda0 writes, 0x637988 reads |
| `ChallengeShopMgr.entry_lineup_price` | +0x548c (2 bytes) | verified | 0x57dda0 writes, 0x637988 reads |
| `ChallengeShopMgr.entry_stock_mirror` | +0x548e (2 bytes) | verified | 0x57dda0 writes, 0x637988 reads |
| `ChallengeShopMgr.entry_condition0_met` | +0x5490 (1 bytes) | verified | 0x57dda0 writes, 0x637988 reads |
| `ChallengeShopMgr.entry_condition1_met` | +0x5491 (1 bytes) | verified | 0x57dda0 writes, 0x637988 reads |
| `ChallengeShopMgr.entry_listed` | +0x5492 (1 bytes) | verified | 0x57dda0 writes, 0x637988 reads |
| `ChallengeShopMgr.hint_bitset` | +0x15478 (8 bytes) | verified | 0x57dda0 |
| `ChallengeShopMgr.area_open` | +0x17dd6 (320 bytes) | verified | offsets 0x7dd6..0x7dde stride 10 in the static code reading |
| `ChallengeShopMgr.sweep_cursor` | +0x1860e (2 bytes) | verified | 0x630460 |
| `ChallengeShopMgr.lineup_day` | +0x18618 (4 bytes) | verified | 0x57dda0 |
| `Save.guest_purchase_history` | +0x6ae700 (8 bytes) | verified | 0x608654 / 0x608920 |
| `Save.shop_purchase_records` | +0x6ae708 (16376 bytes) | verified | readers 0x5bdb4c, 0x5bdc5c, 0x5bdcd4 |
| `Save.shop_lineup_slots` | +0x6b77c0 (180 bytes) | verified | record builder / restock |
| `Save.shop_lineup_day` | +0x6b7870 (1 bytes) | verified | 0x632380 |
| `Save.life_coins` | +0x7416ac (4 bytes) | verified | 0x645ebc/0x645ee8 and inline in 0x637480 |
| `Save.cloud_challenge_shop_info` | +0xf9317c (1024 bytes) | verified | 0x570bfc, 0x5bd8fc |
| `Save.cloud_shop_info_v2` | +0xf9357c (16384 bytes) | verified | kind 8 reader |
| `Save.cloud_guest_purchases_daily` | +0xfd84b0 (180 bytes) | verified | families study correction |
| `ShopScreen.lock_flags` | +0xb0 (8 bytes) | verified | written by 0xf132c0, read by the buy handler |

### Hook sites: Shop and money

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x21f38c | 0xd503237f |  | likely | host-side handler (vtable slot) of a visitor buy request, only on stage 0x11: checks entry 1..0x7fe, count, stock, allowed item 0xe89134, takes price (0x5bc67c), calls 0xe88ec8, then price (0x6438c0), stock (0x646ae8), bought bit; returns 1 (listing) |
| main+0x223760 | 0xd503237f |  | verified | host handler of kind 0x1e: balance request bag + payment == mirror + bought item (multiset by full u32 word), entry/handle/lineup checks, then 0x7d27e0 clears the stock; fail replies bag + 0xf2 (static code reading code read) |
| main+0x630fc8 | 0x97e819bf | `Shop::IsAreaOpen` +0x18 | verified | bl to the visitor getter; at 0x630fcc `sub w9, w20, #1` follows, then the visitor answer is ANDed (instruction words checked) |
| main+0x630fcc | 0x51000689 | `Shop::IsAreaOpen` +0x1c | verified | area-1 compare; the visitor/host answer is selected right after this (instruction word 0x51000689) |
| main+0x63e450 | 0x360001c0 | `Shop::GetShopRowItem` +0x98 | verified | visitor test in the row item getter: visitor reads mirror item CM+entry*0x20+0x5480 & 0x1fff (tbz at that address) |
| main+0x648a9c | 0xd503237f |  | verified | row unlock test: starts with row +0x1e entitlement via 0x1154a0, then 0x64aa20 -> 0x630c24 (listing) |
| main+0x78b8e0 | 0x14000002 | `Item::PlaceKitNextToPlayer` +0x1a0 | verified | instruction after the call to 0x12f334; w0 = whether the block was written (discarded by the function) (instruction after bl) |
| main+0xe85e0c | 0x36000240 | `Shop::GetShopRowState` +0x9c | verified | visitor test branch (bit-1-clear rows): host takes 2, visitor falls to hidden (tbz at that address) |
| main+0xe85e2c | 0x360001c0 | `Shop::GetShopRowState` +0xbc | verified | visitor test branch (bit-1-set rows): visitor reads mirror bit via 0x630a34, host reads own record (tbz at that address) |
| main+0xe86520 | 0x360000a0 | `Shop::IsShopRowListed` +0x8c | verified | visitor test: a visitor also needs mirror bit 0x630a34; host skips it (tbz at that address) |
| main+0xe889ac | 0x37000060 | `Shop::BuyShopEntry` +0x144 | verified | tbnz on IsVisitor (bl 0x376c4 at 0xe889a8, word 37000060): a visitor skips the purchase record 0x5bdc5c at 0xe889b4 (record bit 1 of byte +5 at Save+0x6ae709+id*8, CMNDAT), so a member's buy records nothing (capstone 0xe88990..0xe889b8, 0xf15df0..0xf15e40; 0xf15e08 / 0xf15e1c differ only on stage 0x11) |
| main+0xf1330c | 0x97c6a1ac | `Shop::IsShopEntryLocked` +0x4c | verified | mask bit 22 set and (stage 0x11, or offline, or host) -> the entry's flag is 0 at once (read statically) |
| main+0xf13330 | 0x97c6a1ac | `Shop::IsShopEntryLocked` +0x70 | verified | bit 23 visitor lock: mask bit 23 and IsOnline (0x207b0) and not stage 0x11 and IsVisitor (0x376c4) -> flag 0 only if CanVisitorBuyEntry says yes, else flag 1 (read statically to 0xf13364) |
| main+0xf15e08 | 0x97c4862f |  | verified | shop buy handler: visitor on shared island sends the buy to the host, otherwise 0xe88868 runs locally (listing) |


### Functions: Photos

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Camera::PhotoCameraInvertFlags` | main+0x85724 | verified | vtable dump of 0x322ce40 |
| `Player::DisableCharacterInput` | main+0x8b010 | likely | called from 0x259bc0 |
| `Photo::PhotoCameraUpdate` | main+0x8e660 | verified | vtable dump |
| `Photo::PhotoCameraTurn` | main+0x8ee4c | verified | stick x is loaded at 0x8eeec into s10, stick y at 0x8f1e0 into s0 |
| `Photo::PhotoCameraView` | main+0x8fd38 | verified | vtable dump |
| `Session::HandleRequestUpdatePhotoSlotInfo` | main+0x552260 | verified | read the static code reading |
| `Session::HandleRequestUpdatePhotoSlotImage` | main+0x5524a8 | verified | read the static code reading |
| `Photo::PlacePhoto` | main+0x9b6e40 | verified | 0x9b6f40..0x9b6f78 |
| `Photo::EnterPhotoMode` | main+0xfcc54c | verified | 0xfcc5bc..0xfcc5ec |
| `Photo::SdkAlbumEntry` | main+0x112fe94 | verified | 0x112fea4..0x112febc |

### Globals: Photos

| Name | At | Sure | Evidence |
|---|---|---|---|
| `PhotoCameraVtable` | main+0x322ce40 | verified | vtable dump |

### Fields: Photos

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Player.photo_mode_handle` | +0x53c0 (8 bytes) | likely | 0xfcc54c argument |
| `Save.photo_done_history` | +0x6fab09 (1 bytes) | verified | 0x258400 |
| `Save.photo_frame_history` | +0x6fab89 (1 bytes) | verified | effect 1f inline |
| `Save.photo_slot_save_data` | +0x1232b40 (8 bytes) | likely | written via 0x610d70 |

### Hook sites: Photos

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x8eaf0 | 0x940000d7 |  | verified | calls the photo turn 0x8ee4c when the photo camera state +0xe0 = 0 (called from the update path) |
| main+0x8eeec | 0xbd42794a | `Photo::PhotoCameraTurn` +0xa0 | verified | stick x lands in s10 here (photo turn) (load of the stick x in the photo turn) |
| main+0x8f1e0 | 0xbd427d20 | `Photo::PhotoCameraTurn` +0x394 | verified | stick y lands in s0 here (photo turn) (load of the stick y in the photo turn) |
| main+0x2582a4 | 0xd503237f |  | likely | second call site of EnterPhotoMode (0x259bc0) (caller of 0x259bc0) |
| main+0x258400 | 0xd503237f |  | verified | writes m_photoDoneHistory bit 0 at R+0x6fab09+id for positive ids with no owner selection (0x258458..0x258504) |
| main+0x259bc0 | 0xd503237f |  | likely | sets player flow state 7 and camera mode 3; 0x8b010 disables character input; callers 0xfcc54c (main menu choice) and 0x2582a4 (flow read statically, callers listed) |
| main+0x25a4a0 | 0xd503237f |  | likely | returns the camera to mode 0, or mode 4 when the indoor flag is set (read in the code) |


### Functions: Crafting and recipes

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Contents::ActLearnRecipeBCC` | main+0x12c59c | verified | read in the code |
| `Craft::WorkbenchInteract` | main+0x74ce20 | verified | 0x74ce44..0x74cf98 |
| `Craft::WorkbenchSetSlotBit` | main+0x74d508 | verified | 0x74d508..0x74d56c |
| `Craft::WorkbenchCommit` | main+0x74def8 | verified | 0x74df44, 0x74dff0..0x74e110 |
| `Craft::CraftTakeIngredients` | main+0x74e8a4 | verified | 0x74f3c4..0x74f410 |
| `Craft::CraftGiveOutput` | main+0x74eae0 | verified | 0x74ebbc..0x74ed1c |
| `Craft::BuildStartApply` | main+0x8603dc | verified | slot reads |
| `Craft::BuildStatusQuery` | main+0x87d940 | verified | static code reading read |
| `Craft::SwapGridPages` | main+0xa70664 | verified | seen in a live run |
| `Recipe::BuildRecipeIdList` | main+0xe634e0 | verified | called by the list fill 0xef0b80 |
| `Ui::QuantityPickerCtor` | main+0xec014c | verified | static read |
| `Craft::CraftGridCellFrame` | main+0xed29b8 | verified | read in the code |
| `Ui::MaterialsScreenCtor` | main+0xee6e64 | guess | static layout; role = crafting screen is a guess |
| `KeyGuide::MakeRequestKeyGuide` | main+0xee81d0 | guess | static reading only |
| `Craft::CraftScreenSetup` | main+0xeeabe0 | verified | vtable slot |
| `Craft::CraftScreenSortActionThunk` | main+0xeeae10 | verified | read statically |
| `Craft::CraftScreenOpen` | main+0xeeae14 | verified | entry hooked and confirmed in a live run |
| `Craft::CraftScreenSlot40` | main+0xeec540 | guess | static reading only |
| `Craft::CraftScreenFrame` | main+0xeec660 | verified | seen in a live run |
| `Craft::CraftScreenSlot58` | main+0xeed50c | verified | seen called in a live run |
| `Craft::DrawCraftDetailPane` | main+0xeed680 | verified | seen in a live run |
| `Craft::OpenSortPopup` | main+0xeef6b4 | verified | called by 0xeeecb0 |
| `Craft::FillCraftListWithCursor` | main+0xef0734 | verified | read in the code |
| `Craft::FillCraftList` | main+0xef0b80 | verified | runs on open and every tab change (rebuilt on L / R); argument order per runtime: first is the list, second the tab category |
| `Craft::CraftGridHeader` | main+0xef0d00 | guess | static reading only |
| `Craft::CraftScreenCtor` | main+0x10381ac | verified | runtime log of creation plus static read |
| `Ui::GridHeaderCtor` | main+0x1038368 | verified | class table |

### Globals: Crafting and recipes

| Name | At | Sure | Evidence |
|---|---|---|---|
| `MaterialsScreenVtable` | main+0x3335150 | verified | static read |
| `CraftScreenVtable` | main+0x333cf28 | verified | children: two grids 0xe4, two detail panes 0xe5, 0xeb, tab bar 0xed, 0x32 |
| `GridHeaderVtable` | main+0x333de78 | verified | class table |

### Fields: Crafting and recipes

| Name | At | Sure | Evidence |
|---|---|---|---|
| `CraftGrid.columns` | +0x78 (4 bytes) | verified | runtime grid log lines |
| `CraftGrid.model` | +0x80 (8 bytes) | verified | runtime grid log lines |
| `CraftScreen.child_table` | +0x48 (8 bytes) | verified | read statically |
| `CraftScreen.action_list` | +0x78 (8 bytes) | verified | seen in a live run |
| `CraftScreen.station_args` | +0x80 (8 bytes) | verified | seen in a live run |
| `CraftScreen.tab` | +0xa4 (1 bytes) | verified | read statically and in a run |
| `CraftScreen.state` | +0xa8 (4 bytes) | verified | seen in a live run |
| `CraftScreen.shown_recipe` | +0xb0 (2 bytes) | verified | read statically |
| `CraftScreen.kind_cursor_table` | +0xc0 (16 bytes) | verified | +0xc8 = 0xa seen |
| `Recipe.result_item` | +0x12 (2 bytes) | verified | runtime (17 recipes -> names) |
| `Recipe.type` | +0x21 (1 bytes) | verified | runtime |
| `Save.recipe_history` | +0x6cfdec (6 bytes) | verified | effect 03 and the learn function |
| `Save.recipe_records` | +0x6cfdf0 (6 bytes) | verified | 0x2e7240 |
| `Save.craft_count` | +0x7416b0 (4 bytes) | likely | 0x74e1fc increments it |

### Hook sites: Crafting and recipes

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x2e7240 | 0xd503237f |  | verified | learn recipe: sets bit 1 and a count word of the recipe history Save+0x6cfdec+id*6 (id 1..1499); returns early when known (read in the static code reading code) |
| main+0x2e75c0 | 0xd503237f |  | verified | (player, ids, n, ...) learns n recipes; returns 1 only if any was new (grant category 0x15 returns 0 when all known) (body read and a player log) |
| main+0x2f5260 | 0xd503237f |  | likely | notice shown when the recipe was already known (unless quiet) (called from 0x2e7240 on the early return) |
| main+0x2f5480 | 0xd503237f |  | likely | notice shown after a recipe is learned unless quiet (event rows 0xe98 / 0x1092); 0x2f5260 is the known-recipe variant (called from 0x2e7240) |
| main+0x78b808 | 0x79403ba9 | `Item::PlaceKitNextToPlayer` +0xc8 | verified | ldrh w9,[x29,#0x1c] reads back the player's cell z (u16); x (u32 x \| y<<16) at x29+0x18; joined as x10 \| x9<<32 into x1 of 0x788b50(w0 = actor+4 & 0xfff, x1 = cell, w2 = actor+4 >> 30, x3 = &out) (disassembly; encoding 79403ba9; the cell units equal the party cells by reading only) |
| main+0xeeecb0 | 0xb940a808 |  | verified | handler for action 0xbc (via 0xeeae10): state +0xa8 1 -> 3, sound 3, then 0xeef6b4(screen) opens the sort popup (registered by 0xeeabe0 (actions 7, 8, 0xa5, 0xb2, 0xbc)) |
| main+0xef0c38 | 0xa940a3e2 | `Craft::FillCraftList` +0xb8 | verified | right after the call to 0xe634e0: local vector {u16* ids at [sp+8], count [sp+0x10]} on the stack; w21 = list, w20 = tab category (seen in a live run; a recipe-id filter can compact the ids here) |


### Functions: Storage boxes

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Storage::GetContainerTypeRange` | main+0x3424d4 | verified | listing |
| `Session::SerializeJoinHolder` | main+0x573d60 | verified | read the static code reading and its source/destination offsets |
| `Storage::GetContainerSliceAndStore` | main+0x5b1c84 | verified | read statically |
| `Storage::ResolveDescriptorBacking` | main+0x5b32a4 | verified | caller audit |
| `Storage::ContainerTypeOfCharacter` | main+0x5b35f4 | verified | static code reading |
| `Storage::NormalContainerStore` | main+0x5bc41c | likely | call shape from 0x2876a4 |
| `Storage::GetContainerSlotBaseForScreen` | main+0x5bc618 | verified | listing and call list |
| `Gimmick::FindCabinetRecordForCell` | main+0x753420 | verified | disassembly |
| `Storage::ApplyContainerSnapshot` | main+0x765f00 | verified | listing 0x765f00..0x7660ac |
| `Storage::AllocateStorageBoxId` | main+0x776540 | verified | does not check or clear the item slice, so a new box can get an id whose slice still holds items; callers 0x7725c0 and 0x774f80 |
| `Gimmick::MaterialsDropListedAndSum` | main+0x78d320 | verified | listing |
| `Storage::RemoveStorageBoxDropContents` | main+0x7b4fc0 | verified | 0x773da0 / 0x5da088 release the record; only the box's own id is walked |
| `Storage::FindOpenScreenById` | main+0x7b5aa0 | verified | 0x7bce98 caller |
| `Storage::StorageBoxRemoveHandler` | main+0x7bca60 | verified | item 0x7fd -> gimmick 0x1a -> vtable 0x3268000, +0xe0 = 0x7bca60; local pickup passes a null output; gimmick 0xa4 uses 0x83d6a0 |
| `Gimmick::MaterialsDropSlot22` | main+0x7e633c | verified | listing 0x7e639c..0x7e6430 |
| `Gimmick::MaterialsDropScreenOpenClose` | main+0x7e6680 | verified | listing |
| `Gimmick::MaterialsDropClose` | main+0x7e67c0 | verified | listing |
| `Gimmick::MaterialsDropUseAfterGrant` | main+0x7e77a4 | verified | listing 0x7e7890..0x7e78c4 |
| `Ui::SetContainerFramePose` | main+0xa67f64 | verified | verified in a game |
| `Ui::OpenDepositScreen` | main+0xa94b38 | verified | xrefs |
| `Storage::GetSlotByIndex` | main+0xe6d930 | verified | caller audit |
| `Storage::SetStagedSlot` | main+0xe6df5c | likely | caller audit |
| `LinkPlay::OnlineContainerMoveRequest` | main+0xe6e4fc | verified | read statically; treated as synced |
| `Storage::GetSelectedSubrange` | main+0xe6ecd0 | likely | caller audit |
| `Storage::MoveHeldToDescriptorSlot` | main+0xe6f280 | likely | caller audit |
| `Storage::SwapTwoDescriptorSlots` | main+0xe6f464 | likely | caller audit |
| `Storage::TransferCountHeldSlot` | main+0xe6f78c | likely | caller audit |
| `Storage::TransferBetweenDescriptors` | main+0xe6f984 | likely | caller audit |
| `Storage::CommitTempToContainer` | main+0xe709c0 | verified | runtime write traps |
| `Storage::TakeOutListHoldsItems` | main+0xe8d4a0 | verified | listing (w3 = wzr at 0xe8d59c) |
| `Storage::TakeOutAll` | main+0xe8d6a0 | verified | 0xe8d7e8, 0xe8da6c, 0xe8db14 |
| `Storage::ValidateContainerScreen` | main+0xfef220 | verified | read in the code |
| `Storage::MatchOpenContainerScreen` | main+0xff08c0 | verified | world removal of a box closes its open screen through it (0x7bce98 / 0x7bd074 / 0x83da80); 0x7b5aa0 re-derives the id from the entity cell and compares |
| `Storage::ContainerPageSelectorCallback` | main+0xff19bc | verified | observed through writing ids and index in a live run |
| `Storage::StageContainer` | main+0xff359c | verified | read at 0xff35d0 |

### Globals: Storage boxes

| Name | At | Sure | Evidence |
|---|---|---|---|
| `ContainerKindStoreTable` | main+0x2808bcc | verified | code image layout |
| `ContainerSlotCountTable` | main+0x280baf0 | verified | read statically |
| `ContainerFirstSlotTable` | main+0x280bb2e | verified | used by the slice resolvers 0x5b1c84 / 0x2ee4bc |
| `TakeOutScreenVtable` | main+0x33373a0 | verified | class method table and listings; no role getter and no request send in any of them |
| `StageStoreTable` | main+0x3484c48 | verified | static read |
| `ContainerScreenStaging` | main+0x36853b0 | verified | snapshot 0xe70dc4 silently truncates when full; commit 0xe709c0 clears destination slots past the source length |

### Fields: Storage boxes

| Name | At | Sure | Evidence |
|---|---|---|---|
| `ContainerPanel.cached_type` | +0xc1 (1 bytes) | verified | the cell painter 0xfe4894 reads type and id from the panel, not from the screen |
| `ContainerPanel.cached_id` | +0xd4 (2 bytes) | verified | read by the cell painter 0xfe4894 |
| `Save.member_containers_saved` | +0x6ceed0 (3840 bytes) | verified | capstone |
| `Save.storage_root` | +0x14c2a40 (8 bytes) | likely | call args |
| `Save.member_containers` | +0x1717528 (3840 bytes) | guess | selection in 0x2876a4 via 0x2a18e4; flushed through 0x5bbe20 on leave |

### Hook sites: Storage boxes

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x2155e0 | 0xd503237f |  | verified | builds a container snapshot gated at 80 entries into a 0x41a-byte buffer (sync or event use is a guess) (read in the code) |
| main+0x2160c0 | 0xd503237f |  | verified | clamps a container's slot count to 20 after 0x2ee4bc (compare 0x14); purpose unknown (read in the code; sibling 0x221d00) |
| main+0x2211a0 | 0xd503237f |  | verified | reads up to 80 entries into a stack array and writes back with 0x2354e4(first+i) (read in the code) |
| main+0x222a20 | 0xd503237f |  | likely | Link Play pickup request handler (host side); one of the drop-manager spawn callers; checks the bag mirror (named in the host request-check RE; listed among 0x74f7a0 callers) |
| main+0x2354e4 | 0xd503237f |  | verified | (H, list, index, &stack, 0, &containerId) resolves storage via 0x5b1c84, writes the packed payload, clamps count to stack max (0x2355a0..0x235648) |
| main+0x2876a4 | 0xd503237f |  | verified | (actor id, &first, &count) picks a character's item container: type 0x5b35f4(actor); online, owner = 0x2a18e4(the character's m_Friend parent user id at record+8) -> member index; host's own -> 0x5bc41c, idx 0..3 otherwise -> Save+0x1717528 + idx*0x3c0; table counts u16 main+0x280baf0[type], first u16 main+0x280bb2e[type] (static code reading) |
| main+0x2edf64 | 0xd503237f |  | likely | swap/move executor over a descriptor: checks descriptor slot +0xc against bag/store capacity, gets each backing with 0x5b32a4 (caller audit) |
| main+0x2ee1e4 | 0xd503237f |  | verified | with 0x2ee550: a third take (0xe8db80) to a chosen bag slot through descriptors; the source descriptor's +0x14 temp byte is 0 so it removes from the own store (disassembly) |
| main+0x2ee4bc | 0xd503237f |  | verified | (type, id, &first, &count): slice arithmetic as 0x5b1c84 without picking a store (used by the sort to find a container's slots) |
| main+0x2ee550 | 0xd503237f |  | verified | container transfer/merge executor: checks slot indexes against 130 (bag) or 1509 / 30633 (stores), resolves both descriptors' stores, adds the first slot to each index before moving (code at 0x2ee6f4..0x2ee750 via 0x5b31d4) |
| main+0x2ee774 | 0xd503237f |  | verified | container take: adds the item to the selected bag (0x2e70e0), shows notices 0x2e51d8 / 0x2e5fc0 / 0x2e6420, then removes from the source via 0x5b1c84(.., kind w21, id w24, w3 = IsVisitor (0x2eea70)) and decrements slot*16 (+0xc count; at 0 the item word is cleared to bit 31) (0x2ee7c4..0x2ee9a4, 0x2eea6c..0x2eead8; on a visitor removal resolves to R+0x170f658 for kinds 0x14 / 0x1a so the own slot keeps the item) |
| main+0x2eea74 | 0x12000003 | main+0x2ee774 +0x300 | verified | after 'bl IsVisitor' at 0x2eea70, 'and w3, w0, #1' (word 0x12000003) makes w3 the use-temp flag of 0x5b1c84, so a visitor's removal goes to the temp list R+0x170f658; x23 (item pointer) is overwritten at 0x2eea2c before it, so callers are told apart only by the frame-record LR [x29+8] (disassembly) |
| main+0x2ef480 | 0xd503237f |  | likely | sort/compact one container: passes store+first and count to 0x5b3420 then re-resolves for 0x5b25e0 (caller audit) |
| main+0xff939c | 0xd503237f |  | verified | sets the container panel page (+0xd9), rebuilds the grid, repaints and updates the dots (called by the selector callback 0xff19bc) |
