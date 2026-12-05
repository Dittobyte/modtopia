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


### Functions: Link Play: sessions and players

| Name | At | Sure | Evidence |
|---|---|---|---|
| `GameShare::HasSecondLocalPlayer` | main+0x207d4 | verified | body read |
| `Online::IsVisitor` | main+0x376c4 | verified | disassembly: byte load at +0x90 then bit-field extract of bit 2 (a later correction of the older online reading) |
| `Session::IsOnline_Alt` | main+0x52440 | verified | cross-reference scan |
| `Session::GameMgrCtor` | main+0x52768 | verified | store of zero to +0x90 seen in the disassembly |
| `LinkPlay::IsHost` | main+0xa40bc | verified | role census getter list; tail-called by talk condition 21 |
| `Session::GetMemberRecord` | main+0xb19d8 | verified | read the static code reading |
| `Session::BuildHostMask` | main+0xbb740 | verified | argument construction read at the call |
| `LinkPlay::SessionMaskGetterFirst` | main+0xbb778 | verified | read statically |
| `LinkPlay::SessionMaskBit22` | main+0xbb9bc | verified | one of the per-bit getters |
| `LinkPlay::SessionMaskBit23` | main+0xbb9e0 | verified | link-play interact/story options therefore do not change the shop check |
| `LinkPlay::DropDetector` | main+0xbca8c | verified | branch reading incl. the stage 0x11 compare |
| `Session::OnlineTeardownStep` | main+0xbcbb0 | verified | callers via cross-reference scan; teardown role from the session-lost study |
| `Travel::FileTrip` | main+0xbd45c | verified | disassembly; callers 0x5483a0, 0xe800ac tail call, 0xfb9ea0 pause menu |
| `Session::SendStageMove` | main+0xbd84c | verified | read the static code reading; send via 0x25af98 or 0x25b050 by 0x25af7c |
| `LinkPlay::CloseTheConnection` | main+0xbdc68 | verified | REA static code reading |
| `GameShare::EndGameShare` | main+0xbdd28 | verified | listing; called via 0xe81788 |
| `Session::ShowStageMoveNotice` | main+0xbde60 | verified | read the static code reading |
| `Session::ShowMemberTripNotice` | main+0xbe200 | verified | read the static code reading |
| `Session::GameShareStart` | main+0xbf054 | verified | 0xbf054..0xbf098 |
| `Player::IsGameShareEnding` | main+0xbf220 | verified | 0xbf220..0xbf2b0 |
| `Player::IsGuestSlotEnding` | main+0xbf270 | verified | 0xbf220..0xbf2b0 |
| `Session::GameShareEndCleanup` | main+0xbf340 | verified | 0xbf340..0xbf398 |
| `LinkPlay::SendMessageForced` | main+0x30c69c | verified | listing |
| `Session::CopyAllMemberSlotsB` | main+0x30e2d8 | verified | shape from the site census |
| `LinkPlay::IsRequestQueueIdle` | main+0x313418 | verified | call-site scan |
| `Player::OtherPlayerItemUnrolled` | main+0x3aa7c8 | likely | site census |
| `Creature::WriteOnlinePlayerRecords` | main+0x3dc400 | likely | size of the array not traced |
| `LinkPlay::ClearRequestWaitBytes` | main+0x46aa6c | likely | body read; role (request wait bytes) a guess |
| `Action::RequestGuestInteractionCancel` | main+0x477d80 | verified | 0x477db0..0x477ef8; callers 0x1132f48, 0x113347c |
| `Player::OtherPlayerItemUser` | main+0x4a9cd4 | verified | site census of actor items |
| `LinkPlay::RaiseGameReplicationKind` | main+0x4b1d54 | verified | listing |
| `Session::NetUpdate` | main+0x531aa4 | verified | static code reading |
| `Session::SessionFlagCheck` | main+0x531eb0 | guess | used as a veto in 0xe80a4c |
| `LinkPlay::StartHostingWrapper` | main+0x531f04 | verified | callers read |
| `Session::StartHosting` | main+0x531f1c | verified | copies the player-count word into NM+0xb3304; wrapper 0x531f04 calls it |
| `Session::LeaveSession` | main+0x532590 | verified | read the static code reading |
| `Session::IsHostMember` | main+0x533f94 | likely | stated as the call target of authority checks; not read in detail |
| `Session::GetMemberCount` | main+0x534224 | verified | also the source of the play-report player count |
| `LinkPlay::BroadcastCharacterOwnership` | main+0x5345a0 | verified | callee of 0x2af34c |
| `LinkPlay::TripJoinCheck` | main+0x534820 | verified | tests read |
| `Session::GetSessionVersion` | main+0x534c6c | verified | two-instruction body |
| `Session::RefreshMemberRecordsAtStart` | main+0x534c74 | verified | caller of 0x535240 seen in the listing |
| `Session::BuildOwnMemberRecord` | main+0x535240 | verified | read the static code reading; slot NM+0xb3381; sources save+0x13d3a89, +0x74187c, +0x4a26a8, +0x6bee08 |
| `Session::VisitMemberRecords` | main+0x535a04 | guess | MemberAdd routing is corrected by the event delegate table; call-chain role only. |
| `LinkPlay::OnMemberDelete` | main+0x535c80 | verified | only caller 0x66aa9c; delegate hash is MemberDelete |
| `Session::RaiseFailedToGetUserId` | main+0x536cf0 | verified | read the static code reading |
| `Session::SelfDisconnectWrapper` | main+0x5373a4 | verified | callers |
| `Session::SelfDisconnect` | main+0x5373b8 | verified | callers (reason): 0x53bf08 (1 resend data), 0x53ce00 (0 quality), 0x545890 (9), 0x54687c (5 UGC), 0x547d34 (8), 0x561a50 (2 resend count), 0x57c4c4 (7), wrapper 0x5373a4 (its own w0: 6 return-from-background from 0x231df8, 3, 4) |
| `Session::GetMemberAreaInfo` | main+0x537674 | verified | reads NM+0x20d0, NM+0x2700, NM+0x2d80 |
| `Session::SetMemberAreaFlag` | main+0x537700 | verified | read in the listing |
| `LinkPlay::BeginFreeCommunication` | main+0x53783c | likely | seen at menu time |
| `LinkPlay::StoreLinkCode` | main+0x537894 | verified | live visitor runs |
| `LinkPlay::QueueIslandVisit` | main+0x5378b4 | verified | live runs |
| `LinkPlay::GetSessionKey` | main+0x537bc4 | likely | named beside the key in live notes |
| `Session::RaiseJoinFullMember` | main+0x538540 | verified | read the static code reading |
| `Session::RaiseJoinDeviceDeactive` | main+0x5385f0 | verified | read the static code reading |
| `Session::IsNmPhaseBelow19` | main+0x53876c | verified | static code reading |
| `Session::FindMemberNameBlock` | main+0x538abc | verified | static code reading read |
| `Session::SessionMgrCtor` | main+0x53a310 | verified | called by 0x22f520 right after the 0xb3b10 byte allocation |
| `Session::HostDefaultsWriterB` | main+0x53ae58 | verified | store of 4 |
| `Session::PickErrorText` | main+0x53b210 | verified | mapping read statically |
| `Session::NetTick` | main+0x53be50 | verified | static code reading |
| `Session::StartupFsm` | main+0x53bfe4 | verified | order inside the tick |
| `Session::HostHandoverA` | main+0x53c204 | verified | call graph; lock calls seen |
| `Session::HostHandoverB` | main+0x53c8f0 | verified | call graph |
| `Session::CommunicationQualityTimeout` | main+0x53ca60 | verified | static code reading; dt comes from 0x531aa4 so a skipped simulation keeps it counting |
| `Session::PollSessionUsable` | main+0x53cf04 | likely | callers and callee; role from the call shape |
| `Session::HostHandoverC` | main+0x53d370 | verified | call graph |
| `Session::MapEngineStatus` | main+0x53d46c | verified | 6->0xc, 7/8->0xe, 9->0x10, 10->0x12, 0xb->0x14, 0xc->0x16, 0xe->0x18, 0xf->0x1a |
| `Session::CreateParamsInit` | main+0x53d880 | verified | default store of 0x1000100000004 at p+0x220 |
| `LinkPlay::BuildCreateParams` | main+0x53da40 | verified | disassembly of the clamp read |
| `Session::IsSessionConnected` | main+0x53e400 | verified | read the static code reading |
| `Session::HostHandoverD` | main+0x53e4e0 | verified | call graph |
| `Session::ReadKtglHostIndex` | main+0x53eae4 | verified | read the static code reading |
| `Session::RewriteDefaultProperty` | main+0x53ecec | verified | read the static code reading |
| `Session::EnqueueReliableMessage` | main+0x53f300 | verified | read the static code reading; queue entry layout in the notes |
| `LinkPlay::SetRequestSlotMask` | main+0x53fa00 | verified | mask update read |
| `Session::RecordReceivedSequence` | main+0x53fb80 | verified | read the static code reading |
| `Session::CheckPendingMessages` | main+0x53fca0 | likely | listing; table at 0x280a538 |
| `Session::HostDefaultsWriter` | main+0x541640 | verified | store of 4 into NM+0xb3304 |
| `Session::JoinSyncApply` | main+0x541cbc | verified | read the static code reading; kind at msg+0x30, tag +0x34, chunk index +0x36, payload +0x28 |
| `Session::HostRequestJoinSyncHandler` | main+0x542600 | verified | capstone 0x5426a0..0x542998 |
| `LinkPlay::HostJoinRequestCheck` | main+0x5463c0 | verified | shape read |
| `Session::ShowOnlineError` | main+0x547278 | verified | read the static code reading |
| `LinkPlay::ReceiveWithDedupe` | main+0x547980 | verified | callers scanned; ring size read |
| `Session::SendWithResend` | main+0x547b18 | verified | read the static code reading |
| `Session::HandleMemberNetworkData` | main+0x547c94 | verified | compare against R+0x13d3a89 followed by the disconnect raise |
| `Session::HandleRequestSessionMemberNetworkData` | main+0x548308 | verified | read the static code reading |
| `Session::HandleRequestRejectMember` | main+0x5483a0 | verified | read the static code reading |
| `Session::HandleResponseRejectMember` | main+0x548684 | verified | read the static code reading |
| `Session::HandleRequestCloseSession` | main+0x548704 | verified | read the static code reading |
| `LinkPlay::EntityReplicationHandler` | main+0x54870c | verified | vtable and call read |
| `Session::ReceiveCharacterHostReplication` | main+0x548988 | verified | vtable slot read |
| `Session::ReceiveReplication` | main+0x548c08 | verified | read the static code reading; result logged as SuccessEntityFlag |
| `Session::SendReplication` | main+0x548c78 | verified | read the static code reading |
| `Session::ReceiveGameReplication` | main+0x548dd4 | verified | vtable slot read; 0x549b00 is slot 22 |
| `Session::ApplyGameReplication` | main+0x548e60 | verified | read the static code reading; slot 21 override 0x548dd4 |
| `Session::HandleJoinSync` | main+0x549d00 | verified | thin relay seen in the static code reading |
| `Session::HandleRequestJoinSync` | main+0x549d58 | verified | thin relay seen in the static code reading |
| `Session::HandleChangeBlock` | main+0x549d8c | verified | read the static code reading |
| `Session::HandleAddParts` | main+0x54a62c | verified | read the static code reading |
| `Session::HandleRemoveParts` | main+0x54a97c | verified | read the static code reading |
| `Session::HandleReplaceParts` | main+0x54b1c0 | verified | read the static code reading |
| `Session::HandleRequestReturnNpc` | main+0x54bfa4 | verified | read the static code reading |
| `Session::HandleDeleteNpc` | main+0x54c228 | verified | read the static code reading |
| `Session::HandleBreakBlock` | main+0x54c898 | verified | read the static code reading |
| `Session::HandleSyncCharacterOwnership` | main+0x54c954 | verified | read the static code reading |
| `Session::HandleRequestDropItem` | main+0x54d9e4 | verified | read the static code reading |
| `Session::HandleAccessRoomRequest` | main+0x54dde4 | verified | read the static code reading |
| `Session::HandleAccessRoomResponse` | main+0x54e0ac | verified | read the static code reading |
| `Session::HandleSyncPickUpPlacedParts` | main+0x54e284 | verified | read the static code reading |
| `Session::HandleSyncKairikiParts` | main+0x54e44c | verified | read the static code reading |
| `Session::HandleTram` | main+0x54e64c | verified | read the static code reading |
| `Session::HandleDamageToCharacter` | main+0x54ec44 | verified | read the static code reading |
| `Session::HandleSyncPartsActivate` | main+0x54ecc4 | verified | read the static code reading |
| `Session::HandleSyncControlHumidity` | main+0x54f0b4 | verified | read the static code reading |
| `Session::HandleStageMove` | main+0x54f1f4 | verified | read the static code reading; vtable of the message 0x3256c90 |
| `Session::HandleIslandCommand` | main+0x54f3a8 | verified | read the static code reading; calls 0x9a50ac, 0x9a518c, 0x9a5260 |
| `Session::HandleRequestResourceUse` | main+0x5506dc | verified | read the static code reading |
| `Session::HandleRequestResourceUseLarge` | main+0x550818 | verified | read the static code reading |
| `LinkPlay::OnResponseResourceUse` | main+0x550b08 | verified | listing |
| `Session::HandleEntryOperationDirection` | main+0x551024 | verified | read the static code reading |
| `Session::HandleMinigameCommand` | main+0x55177c | verified | read the static code reading |
| `Session::HandleRequestHomeNaviPartyNpc` | main+0x551ffc | verified | read the static code reading |
| `LinkPlay::HandleRequestGimmickOwnership` | main+0x5529bc | verified | static skim, message row 34 |
| `Session::HandleRequestNpcTaskRequest` | main+0x5536a0 | verified | read the static code reading |
| `Session::HandleRequestNpcTaskResponse` | main+0x554154 | verified | read the static code reading |
| `Session::HandleRequestNpcGathering` | main+0x5542cc | verified | read the static code reading |
| `Session::HandleRequestPickUpPlacedPartsRequest` | main+0x5545b0 | verified | read the static code reading |
| `Session::HandleRequestPickUpPlacedPartsResponse` | main+0x554854 | verified | read the static code reading |
| `Session::HandleRequestCharacterOwnershipRequest` | main+0x554a60 | verified | read the static code reading |
| `Session::HandleRequestCharacterOwnershipResponse` | main+0x556a14 | verified | read the static code reading |
| `Session::HandleRequestKairikiPartsRequest` | main+0x55950c | verified | read the static code reading |
| `Session::HandleRequestKairikiPartsResponse` | main+0x559b9c | verified | read the static code reading |
| `Session::HandleRequestNpcPopExecutorAccessRequest` | main+0x55a0c0 | verified | read the static code reading |
| `LinkPlay::HandleMsg27InteractCreature` | main+0x55a39c | verified | read |
| `Session::HandleSyncNpcFirstContactResponse` | main+0x55a538 | verified | read the static code reading |
| `Session::SetGameMgrSlotMask` | main+0x55a6f4 | verified | mask builder; readers not listed |
| `Session::HandleSurveyCommand` | main+0x55aa54 | verified | read the static code reading |
| `Session::HandleColliderInterfaceOwnershipRequest` | main+0x55b1b0 | verified | read the static code reading |
| `Session::HandleColliderInterfaceOwnershipResponse` | main+0x55b4f4 | verified | read the static code reading |
| `Session::HandleNotice` | main+0x55b720 | verified | read the static code reading |
| `Session::HandleDowsing` | main+0x55bbe8 | verified | read the static code reading |
| `Session::HandleRelicHappeningStart` | main+0x55bd60 | verified | read the static code reading |
| `Session::HandlePopSeaLegendChara` | main+0x55be5c | verified | read the static code reading |
| `Session::HandleReserveFuwanteCallRequest` | main+0x55c4c0 | verified | read the static code reading |
| `Session::HandleReserveFuwanteCallResponse` | main+0x55c804 | verified | read the static code reading |
| `Session::HandleFriendInventory` | main+0x55c940 | verified | read the static code reading; kind at msg+0x40 |
| `Session::HandleRequestRepopHomelessNpcForSearch` | main+0x55d20c | verified | read the static code reading |
| `Session::RegisterMessageDelegates` | main+0x55d2e0 | verified | read the listing |
| `Session::ResendPump` | main+0x5618a0 | verified | static code reading |
| `Session::MemberDataPump` | main+0x565720 | verified | call chain |
| `Session::JoinSyncJoinerStep` | main+0x56f600 | verified | read the static code reading; member property reads and the request sends per phase |
| `Session::JoinSyncWorldReceived` | main+0x56fb70 | verified | read the static code reading |
| `Session::JoinSyncPickFirstArea` | main+0x56fd00 | likely | role inferred from the position reads against the area table at world+a*0xc040 |
| `Session::JoinSyncFinish` | main+0x56ffe0 | verified | read the static code reading |
| `Session::SendJoinWorldChunks` | main+0x570320 | verified | read the static code reading; goes out through 0x53f300 |
| `Session::BuildJoinWorldSnapshot` | main+0x5708a0 | verified | read the static code reading: fixed serialiser order, zlib init/deflate/end calls, buffer size constant |
| `Session::JoinSyncDestructor` | main+0x570bc8 | verified | read the static code reading |
| `LinkPlay::JoinSnapshotPart1` | main+0x570bfc | verified | pseudocode read; talk table is not in this snapshot |
| `LinkPlay::BuildJoinAreaOrder` | main+0x570e40 | verified | called from the host snapshot 0x5708a0 and joiner handler 0x541cbc |
| `LinkPlay::JoinWriteCommonHost` | main+0x571f40 | verified | listing: no bl, constants only |
| `LinkPlay::JoinReadCommonMirror` | main+0x572200 | verified | listing |
| `LinkPlay::JoinStagePart` | main+0x572454 | verified | listing: constants only, no bl |
| `LinkPlay::JoinSnapshotResidents` | main+0x573f80 | verified | pseudocode read |
| `LinkPlay::JoinSnapshotStageRecords` | main+0x574198 | verified | pseudocode read |
| `Session::SendJoinAreaChunks` | main+0x574580 | verified | read the static code reading |
| `Session::BuildJoinAreaBlob` | main+0x574b40 | verified | read the static code reading; entity list comes from 0x1a7970 |
| `LinkPlay::MirrorFillOnJoin` | main+0x575644 | verified | body is a stage test plus a tail call; caller at 0x542994 ignores x0 |
| `Session::ReadGameEventKindB` | main+0x57e3d4 | verified | read the static code reading |
| `LinkPlay::ReplicationReadKind0x27` | main+0x57e718 | verified | pseudocode read |
| `LinkPlay::ReplicationReadKind0x17` | main+0x57f2dc | verified | pseudocode read |
| `Session::SerializeGameEventKindB` | main+0x57fc10 | verified | read the static code reading |
| `Ability::AbilityActionGate` | main+0x5a55c8 | verified | read the static code reading; mode byte *(*(GM-global)+0x28) picks own / save bytes / host record |
| `LinkPlay::ReadMemberUuidsUnrolled` | main+0x5b7100 | verified | unrolled loads read |
| `Save::GuestRuntimeReset` | main+0x5bb45c | verified | 0x5bb45c..0x5bb4bc |
| `Save::GuestRuntimeSeed` | main+0x5bb4e0 | verified | 0x5bb514..0x5bb550; join copy 0x5bb54c |
| `Save::GetSlotUuid` | main+0x5d62d4 | verified | UUID table at R+0x13d32ff + slot*0x11 |
| `Save::GetSlotUuidB` | main+0x5d6304 | verified | listed as getter |
| `Session::BaseMessageHandler` | main+0x65c7ec | verified | read the static code reading |
| `Session::ChangeHostListener` | main+0x66ab7c | verified | read the static code reading; slot 0 0x66ab68 tests the hash |
| `LinkPlay::BuildCharacterReplication` | main+0x684080 | likely | cited from earlier notes |
| `Session::LeaveCallback` | main+0x692a80 | verified | read the static code reading |
| `Session::BuildGameReplication` | main+0x694540 | verified | static code reading via a created function; per-kind serialiser dispatch |
| `LinkPlay::SyncGimmickOwnershipCtor` | main+0x74fd48 | verified | listing |
| `LinkPlay::WriteContainerSnapshot` | main+0x7662e0 | verified | named as its writer |
| `LinkPlay::ReadAllMemberUuids` | main+0x998cc0 | verified | loop read |
| `LinkPlay::MemberRoleCode` | main+0xe7a878 | verified | hand pass |
| `Session::SessionMgrTick` | main+0xe7bd54 | verified | read in the listing |
| `Session::SmEnterState` | main+0xe7c1a0 | verified | jump table decode |
| `LinkPlay::StoreVisitedIslandA` | main+0xe7cb40 | likely | named in the call chain |
| `LinkPlay::StoreVisitedIslandB` | main+0xe7ccb0 | likely | named in the call chain |
| `Settings::HostFlow` | main+0xe7d508 | verified | unnamed argument[0x17] load in the listing |
| `Session::OpenSessionWithCode` | main+0xe7d644 | verified | menu and direct call produce the same record and states in a live run |
| `Session::RequestSearchByCode` | main+0xe7d79c | verified | state-to-call map |
| `Session::SearchSessions` | main+0xe7d8d0 | verified | direct call in a live run |
| `Session::RejectMember` | main+0xe7da08 | verified | listing |
| `Session::MapEngineStatusToSmState` | main+0xe7db24 | verified | table bytes vs targets |
| `LinkPlay::BuildIslandList` | main+0xe7dda0 | verified | called from home on host and visitor in live runs |
| `LinkPlay::PrepareIslandList` | main+0xe7e1cc | verified | live runs |
| `LinkPlay::LinkCodeGate` | main+0xe7e89c | verified | live runs |
| `LinkPlay::CreateCloudSession` | main+0xe7e978 | verified | live runs; command word read 0 afterwards, not 0xd |
| `LinkPlay::SearchSessions` | main+0xe7eb5c | verified | live runs on host and visitor |
| `LinkPlay::JoinSession` | main+0xe7ecc0 | verified | live visitor runs |
| `LinkPlay::HandleVisitResult` | main+0xe7ee84 | verified | live runs: needed before go-online and search, a bare acknowledge makes the search fail |
| `LinkPlay::TakeSessionResult` | main+0xe7efc4 | verified | live runs; without it state 0xb waits its 5 s timer |
| `Session::HasSmErrorBits` | main+0xe7fc14 | verified | short body |
| `Session::RequestJoin` | main+0xe7ffc8 | verified | state-to-call map and gate reading |
| `Session::GoBackHome` | main+0xe800ac | verified | branches read; returns 0 for a visitor with another member |
| `Session::RequestEngineReset` | main+0xe80140 | verified | state write and callers |
| `Session::PreJoinCheck` | main+0xe80a4c | verified | compares read in the listing |
| `LinkPlay::PickIslandListEntry` | main+0xe8105c | verified | menu and direct call in live runs |
| `LinkPlay::GoOnline` | main+0xe81148 | verified | live runs on host and visitor |
| `Session::RequestTripCurrentStageB` | main+0xe815e0 | likely | gates read |
| `Session::RequestTripCurrentStageA` | main+0xe81668 | likely | gates read; chains from the menu |
| `Session::StartGameShare` | main+0xe8170c | verified | 0xe8170c..0xe81784; stores mode bit at SM+0x1a68 and u64 1 at +0x1a6c |
| `Session::EndGameShareMenuEntry` | main+0xe81788 | verified | 0xbdd28..0xbddf0 |
| `Session::RefreshMemberRecordsOnline` | main+0xeb1f90 | verified | caller of 0x535240 seen in the listing |
| `Session::UiTickDriver` | main+0x103a7e0 | verified | jump table main+0x283b385; role of the second name only from another note |
| `GameShare::CreateIndividualDisplays` | main+0x11320f4 | verified | static |
| `Session::GameShareQueueState1` | main+0x1132ef0 | verified | called by 0xbf054 |
| `Session::GameShareStop` | main+0x1132f04 | verified | 0x1132f04..0x1132f5c |
| `Session::GameShareState3` | main+0x11331cc | verified | 0x11331cc..0x11333d8 |
| `Session::GameShareState4` | main+0x1133274 | verified | 0x1133274..0x11333d8 |
| `Session::GameShareState5` | main+0x11333dc | verified | 0x1133414..0x1133480 |
| `Session::GameShareState7` | main+0x113349c | verified | 0x113349c..0x11335c8 |
| `Session::GameShareState1` | main+0x11335cc | verified | 0x1133660..0x11336e0 |
| `Session::ReadGuestNickname` | main+0x1133820 | verified | 0x1133834..0x11338e8 |
| `Session::GameShareState8` | main+0x1133a10 | verified | 0x1133a10..0x1133b94 |
| `LinkPlay::AdhocDeviceUp` | main+0x1ac3f54 | likely | call chain read statically |
| `LinkPlay::LdnJobSetup` | main+0x1ac59c0 | likely | call chain read statically |
| `LinkPlay::LdnWorker` | main+0x1ac5e20 | verified | NodeCountMax is job+0x10 at the CreateNetwork call 0x1ac60b4 |
| `LinkPlay::LdnJobStep` | main+0x1ac694c | likely | function-pointer task chain, copy of +0x220 into the job not traced |
| `LinkPlay::LdnConnect` | main+0x1ac9608 | verified | result mapping read in the listing |
| `LinkPlay::RejectConnectedNodes` | main+0x1ac9d08 | verified | unrolled loop shows the backend is written for LDN 8 nodes |
| `LinkPlay::BuildAdvertiseData` | main+0x1b54d88 | verified | size bound and block count read in the listing |
| `Session::KtglGetMemberId` | main+0x1b6e528 | verified | getter read |
| `Session::KtglSessionUsable` | main+0x1b92208 | verified | read the static code reading |
| `Session::AllocMemberId` | main+0x1b93a00 | verified | memset 0xff then clears ids in use from member+0x362; inline bitset up to 0x100 ids, heap above |
| `Session::CacheMaxMembers` | main+0x1b93d38 | verified | one store |
| `Session::AddMember` | main+0x1b93e2c | verified | allocator and setter calls read; vf+0x178 called afterwards |
| `Session::SetMemberId` | main+0x1b9405c | verified | stores read in the listing |
| `Session::KtglGrantHost` | main+0x1b95300 | verified | read the static code reading |
| `Session::KtglSessionSend` | main+0x1b95cac | verified | callee of both senders |
| `Session::KtglEnterSessionLost` | main+0x1b99edc | verified | read the static code reading; also called from 0x1ba0300 and 0x1ba0420 |
| `Session::KtglHostChange` | main+0x1b9c420 | verified | read the static code reading; host id at session+0xe88 |
| `Session::KtglGhostMemberUpdate` | main+0x1b9c960 | likely | role from event names and call shape |
| `Session::KtglGhostPacketReceive` | main+0x1ba0420 | likely | role from call shape |

### Globals: Link Play: sessions and players

| Name | At | Sure | Evidence |
|---|---|---|---|
| `SmTickJumpTable` | main+0x283b385 | verified | jump-table decode |
| `SmEnterJumpTable` | main+0x283b3a2 | verified | jump-table decode |
| `SmStatusMapTable` | main+0x283b3dc | verified | jump-table decode matched against targets |
| `NetHandlerVtable` | main+0x3255088 | verified | handler reached from this table |
| `NetworkMgrPointerSlot` | main+0x3484d68 | verified | Existing GOT table identifies 0x3484d68 -> 0x3561a20. |
| `IsOnlineAltPtr` | main+0x34c0320 | verified | pointer table scan |
| `SessionMgrHolder` | main+0x3561780 | verified | every UI request loads it this way |
| `FallbackMemberRecordPtr` | main+0x3561798 | verified | GOT 0x34840c8; guarded callers of the member-record table fall back to it |
| `GameShareState` | main+0x3561898 | verified | GOT 0x3483e28; 14 direct external reads plus the state machine |
| `NetworkMgr` | main+0x3561a20 | verified | 0x53ca60 adds to +0xb3374 each frame; self-disconnect at 20 s |
| `OnlinePlayerRecordsPtr` | main+0x35659f8 | likely | layout from 111 access sites; meaning of the records is a guess (callers sit in the creature range) |
| `ZeroUuid` | main+0x3566a38 | verified | default for the UUID getter at 0x5d62d4 when the slot is out of range |
| `FallbackPlayerRecord` | main+0x3567c70 | verified | guarded users of the 0x35659f8 table share it |
| `FallbackPlayerObject` | main+0x3568f50 | verified | used by the writer 0x491510 as fallback |

### Fields: Link Play: sessions and players

| Name | At | Sure | Evidence |
|---|---|---|---|
| `GameMgr.game_share_flags` | +0x11 (1 bytes) | likely | seen in selectors and 0x282dc4 |
| `GameMgr.slot_mask` | +0x3b9eb (1 bytes) | verified | mask update |
| `GameShareState.current_state` | +0x18 (4 bytes) | verified | state machine 0x1132f60 copies next to current at the tick |
| `GameShareState.next_state` | +0x1c (4 bytes) | verified | same |
| `GameShareState.mode_or_status` | +0x28 (4 bytes) | verified | 0x112a540 check; state 6 |
| `GameShareState.guest_nickname` | +0x90 (32 bytes) | verified | written by 0x1133820 |
| `KtglCreateParams.max_members` | +0x220 (4 bytes) | verified | ctor and builder |
| `KtglMember.member_id` | +0x362 (2 bytes) | verified | allocator and setter read |
| `LinkPlaySession.state` | +0x0 (4 bytes) | verified | state machine read; probe in a live run |
| `LinkPlaySession.code` | +0x4 (6 bytes) | likely | open-session function reads SM+4 |
| `LinkPlaySession.create_record` | +0xc (4 bytes) | verified | state 6 call |
| `LinkPlaySession.request_lists` | +0x30 (8256 bytes) | verified | 55 sites in 5 functions |
| `LinkPlaySession.host_stage` | +0x60 (1 bytes) | verified | store at 0xe7d6e8 |
| `LinkPlaySession.internet_session` | +0x63 (1 bytes) | likely | writes in 0xe7d644, 0xe7d508, 0xe7e978; StartHosting copy |
| `LinkPlaySession.search_results` | +0x98 (232 bytes) | verified | direct search call in a live run |
| `LinkPlaySession.search_count` | +0x1358 (4 bytes) | verified | as above |
| `LinkPlaySession.online_flags` | +0x1a7c (4 bytes) | likely | gates of the requests |
| `LinkPlaySession.error_bits` | +0x1a80 (4 bytes) | verified | setters and menu close handler read |
| `LinkPlaySession.state_timer` | +0x1a84 (4 bytes) | likely | enter function |
| `LinkPlaySession.left_slot_mask` | +0x2079 (1 bytes) | verified | u8 holds 8 slots only |
| `LinkPlaySession.state_records` | +0x20c0 (1072 bytes) | likely | 245 sites in 21 functions |
| `LinkPlaySession.area_records` | +0x2500 (2144 bytes) | verified | 56 sites in 9 functions |
| `LinkPlaySession.area_bitsets_a` | +0x2d80 (128 bytes) | verified | slot 4 would be the first set of table B |
| `LinkPlaySession.area_bitsets_b` | +0x2e00 (128 bytes) | verified | Cleared by the MemberAdd handler at 0x546190. |
| `LinkPlaySession.session_handle` | +0xb3298 (8 bytes) | verified | read by GetMemberCount |
| `LinkPlaySession.player_count` | +0xb3304 (4 bytes) | verified | copied from settings+0x50 by StartHosting |
| `LinkPlaySession.own_slot` | +0xb3381 (1 bytes) | verified | read by tables guards |
| `LinkPlaySession.engine_command` | +0xb33c4 (4 bytes) | verified | posters check it before writing |
| `LinkPlaySession.engine_status` | +0xb33c8 (4 bytes) | verified | mapping read |
| `LinkPlaySession.local_name_uuid` | +0xb33cd (17 bytes) | verified | read by the join check |
| `LocalPlayersHolder.local_players_minus_one` | +0x232 (1 bytes) | verified | about 50 per-slot loops use 1 + this byte |
| `MultiplayerMenu.state` | +0xa4 (4 bytes) | verified | jump table |
| `MultiplayerMenu.entries` | +0xd0 (20 bytes) | verified | stride read |
| `MultiplayerMenu.method` | +0xf4 (1 bytes) | verified | read in the step |
| `NetManager.request_lists` | +0x30 (8244 bytes) | verified | used by 0x547980 and 0x53fb80 |
| `NetManager.slot_left_mask` | +0x2079 (1 bytes) | verified | table scan |
| `NetManager.slot_state_records` | +0x20c0 (268 bytes) | likely | stride verified; base only likely |
| `NetManager.slot_area_records` | +0x2500 (536 bytes) | verified | site scan of the area users |
| `NetManager.area_set_a` | +0x2d80 (32 bytes) | verified | getter read |
| `NetManager.area_set_b` | +0x2e00 (32 bytes) | verified | accessor read |
| `NetManager.max_players` | +0xb3304 (4 bytes) | verified | copy in 0x531f1c |
| `NetManager.host_member_index` | +0xb3380 (1 bytes) | verified | session notes; unlock check reads it |
| `NetManager.own_slot` | +0xb3381 (1 bytes) | verified | getter 0x25a480 returns it |
| `NetManager.online_status` | +0xb33c8 (1 bytes) | likely | reader census |
| `NetManager.own_name_uuid` | +0xb33cd (1 bytes) | verified | read by the join check |
| `OnlineMgr.startup_fsm_state` | +0xb334c (4 bytes) | verified | live handover runs |
| `OnlineMgr.handover_fsm` | +0xb3350 (4 bytes) | verified | written and watched in live two-instance runs |
| `OnlineMgr.engine_command` | +0xb33c4 (4 bytes) | verified | read once per frame in live runs while calling the SM functions |
| `OnlineMgr.visit_request_state` | +0xb3ae4 (4 bytes) | verified | watched in live visitor runs |
| `Player.net_slot` | +0x5a38 (1 bytes) | verified | getter body; creation passes the net index |
| `Save.member_uuids` | +0x13d32ff (17 bytes) | verified | getters 0x5d62d4/0x5d6304/0x572454; unrolled readers; census |
| `Save.member_records` | +0x14c2a48 (184 bytes) | verified | ~45 users, most guarded with slot & 0xfc; size = one record |
| `Save.talk_records_host_copy` | +0x15567a8 (58800 bytes) | verified | select sites |
| `Save.member_character_id` | +0x1718432 (8 bytes) | guess | scan of accesses; meaning guess |
| `Save.guest_name_record` | +0x1718b04 (32 bytes) | likely | 0x5bb45c resets it |

### Hook sites: Link Play: sessions and players

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0xbb0c4 | 0x9441df90 | `Travel::TripRequestRecordStep` +0x170 | verified | trip tick calls the GameShare stop 0x1132f04 when kind 0xf is processed and the session is playing (0xbb0a4..0xbb0c4) |
| main+0xbb770 | 0x17ffd5fc |  | verified | tail call into the permission-mask builder 0xb0f60 (branch at the start of the per-bit getter block) |
| main+0xbd548 | 0xb9400008 |  | likely | cleanup without a trip used for a host whose session ended (branch of the drop detector) (branch of the drop detector) |
| main+0x20d240 | 0xd503237f |  | verified | block replication apply queue: on apply failure or u32 count at W+0x920da30 == 0x2710 (10000, capacity of the 4-byte entry array at W+0x920da34; next field at W+0x9217674) raises reason 4 and returns (ret 0x20d6c0); host queue target of 0x3f4344 (static code reading; array size by arithmetic) |
| main+0x20ea80 | 0xd503237f |  | verified | applies a received block replication through the entity manager; reaches the world SetBlock 0x137e20 via 0x20eda0 (call chain 0x548c08 -> 0x20ea80 -> 0x20eda0 -> 0x137e20 in the static code reading) |
| main+0x20eda0 | 0xd503237f |  | verified | per-cell block replication worker; no role-gate call; calls 0x137e20 with desc+0xe 0xb/9/0x1b, 0x12e560, 0x137620, 0x17f398 (static read; entry 0x20ea80 needs online + visitor) |
| main+0x214910 | 0x79400008 |  | verified | (block map + 0x9218378) q[0] == q[1]: requests sent == answers taken; used by 0x313418 for a visitor (read in the static code reading) |
| main+0x214924 | 0x12001c28 |  | guess | Helper called with the member slot by the MemberAdd handler at 0x546190; full purpose remains unknown. (call from 0x546190) |
| main+0x214974 | 0xd503237f |  | verified | (queue, record) generic request send: only visitors, type <= 0x22, local player; strict records refused silently while q[0] != q[1] or q[4] < 0x23; copies 0x3b0 bytes (callers ignore the result; a 0x3c0-byte copy is enough to resend) |
| main+0x215900 | 0xd503237f |  | verified | copies the bag into the record (words rec+0, counts rec+0x2cf) for kinds outside mask 0x22008c00 (10, 11, 15, 25, 29); kind at rec+0x3b8 (static code reading code read) |
| main+0x216860 | 0x93401c28 |  | verified | host request handler switch (cases 0x216924..0x22566c); handlers use the member bag mirror through 0x5bc840: 0x2177e8 0x217e84 0x218174 0x21847c 0x218758 0x218df0 0x2197a0 0x21cb64 0x21d620 0x21d79c 0x21dc00 0x21e6f4 0x21eb58 0x21f38c 0x21f748 0x220908 0x220c00 0x220e58 0x2211a0 0x221d00 0x222a20 0x222d20 0x223760 0x2241a0 0x224fe8 0x226180 (enclosing-function search) |
| main+0x21961c | 0x3949d448 |  | verified | host-side apply of a received talk-end record (entries 0x50 bytes); an entry applies only when 0x2cb7ec(actor, sender, 0) passes (0x21b96c) unless entry flag bit 25; static code reading copy of 0x2197a0 area (static code reading ) |
| main+0x21a2a0 | 0x297fbd4c | main+0x2197a0 +0xb00 | verified | hash map (0x235680, sp+592) built from the record item list (130 slots, rec+296 / +813) and the added items (0x82 entries) (read) |
| main+0x21a2f4 | 0x910943f4 | main+0x2197a0 +0xb54 | verified | type 0xb: x24 = 0x5bc840(sender) = the host mirror of the member bag (read) |
| main+0x21acd4 | 0xf9402b28 |  | likely | kind 0xb host handler: x19 &= (map count == 0): the record items and the host mirror of the member bag must balance exactly; then the rec+0xc4 kind checks (0x99486c, 0x809380, 0x64b260) at 0x21acf8 (read) |
| main+0x21b970 | 0x3607fac0 | main+0x2197a0 +0x21d0 | verified | tbz w0,#0 after bl 0x2cb7ec at 0x21b96c: w0 clear skips the whole entry; x0 = sp+0x240 (&u16 actor id), x1 = x29-0x24 (&u8 sender index), w2 = 0 (word 0x3607fac0) |
| main+0x21b97c | 0x36d000e8 | main+0x2197a0 +0x21dc | verified | tbz w8,table 26 where applied entries join (passed test, or flag bit 25 with no test); w8 = the entry flags (word 0x36d000e8) |
| main+0x21c19c | 0xb941b7e8 | main+0x2197a0 +0x29fc | verified | per entry: answer 0 -> 0x21c6d8 -> 0x21c990 skips the entry delta, the friend gift (0x21c46c) and the post-talk action (0x21c8bc..0x21c8f4 -> 0x4b0b50(n): reward list, action 4 = 0x4b6258); drop spawns (0x21b160 path) are skipped too (read) |
| main+0x221d00 | 0xd503237f |  | verified | host check of request kind 0x1a (container store / building-kit deposit): balances the request's bag against the member's mirror; refusal replies with the mirror and text id 0xf2 (read in full: gates, then a counted-map balance, success copies the request bag into the mirror) |
| main+0x226280 | 0xd503237f |  | verified | member-side reply switch on request kind (rec+0x3b8, u16 table main+0x2806fb0); on a host refusal overwrites the whole selected bag from the reply in six kinds (switch and per-kind rollback reads) |
| main+0x226684 | 0xb4001220 | main+0x226280 +0x404 | verified | kind 0x1e reply (inline): null check before the bag rollback (after 0xa9571c) (inline branch read) |
| main+0x2267fc | 0xb4000660 | main+0x226280 +0x57c | verified | kind 0x1d reply (inline): null check before the bag rollback (inline branch read) |
| main+0x226868 | 0xb4000300 | main+0x226280 +0x5e8 | verified | kind 0x1f reply (inline): null check before the bag rollback (after 0xa88eac) (inline branch read) |
| main+0x2287a0 | 0xd503237f |  | verified | kind 0xb reply: sub-switch on rec+0xc4 (0..5), refusal -> bag rollback, then 0x46aa6c(success) (read) |
| main+0x2288ac | 0x37000313 | main+0x2287a0 +0x10c | verified | kind 0xb member reply: bit 0 of the host's answer decides success (-> 0x22890c) or refusal (tbnz on the answer) |
| main+0x2288c4 | 0xb40002a0 | main+0x2287a0 +0x124 | verified | kind 0xb reply: null check after the selected-bag fetch; null path skips the bag rollback and 0x46aa6c (refusal branch read) |
| main+0x228f00 | 0x36000062 |  | verified | kind 0xf reply (PC storage): success returns 1; refusal reads 130 x (u32,u8) from the rec+0x3b0 blob into the selected bag (read) |
| main+0x228f38 | 0xb4000620 | main+0x228f00 +0x38 | verified | kind 0xf reply: null check after the selected-bag fetch on the refusal branch (bag rollback follows) (refusal branch read) |
| main+0x22a200 | 0xd503237f |  | verified | kind 0x1a reply: rec+0x276 bits 1..2 -> object 0x753200 at rec+0x258 coords; kind 0x1e5 -> 0x8446ac; refusal -> bag rollback (read) |
| main+0x22a280 | 0x37000374 | main+0x22a200 +0x80 | verified | kind 0x1a member reply: bit 0 of the host's answer decides success (-> 0x22a2ec) or the refusal path (tbnz on the answer in the disassembly) |
| main+0x22a298 | 0xb40002c0 | main+0x22a200 +0x98 | verified | kind 0x1a reply: null check before the bag rollback; only a refusal reaches it (0x22a280 tests the answer bit first) |
| main+0x22f520 | 0xd503237f |  | verified | allocates NM (0xb3b10 bytes) and constructs it with 0x53a310 (size built as 0x3b10 + (0xb<<16) at 0x22f6cc/0x22f6e0) |
| main+0x22fe44 | 0xd503237f |  | verified | NM teardown; clears the 0x3561a20 pointer at 0x230480 (store read) |
| main+0x23cc00 | 0x39400068 |  | likely | block replication builder; change list at object+0x9069ae0; host/member checks 0x533da0 / 0x533f20 (static code reading via a created function) |
| main+0x24347c | 0xd503237f |  | verified | under NM+0xb3340's mutex: 0x53e400(NM) and 0x1b92208 of the NM's KTGL session (static code reading) |
| main+0x2437d4 | 0xb0019208 |  | verified | engine session status read by SM state 2: 2 hosting, 5 joined, 0 failed (mapping via 0xe7db24) |
| main+0x2437f0 | 0xb0019208 |  | verified | writes -1 over the engine command word and result, freeing the engine; end of HandleVisitResult (live runs) |
| main+0x2476f8 | 0xd503237f |  | verified | posts engine command 7 (open own island: user id step then island open) when an own-island list entry is picked (live runs) |
| main+0x247800 | 0xd503237f |  | verified | posts engine command 9 for GoOnline; refuses while the command word is busy, claims the engine whenever it is idle (live runs) |
| main+0x257e44 | 0xd503237f |  | verified | second online test used by the block / parts senders (gate scan) |
| main+0x25a480 | 0xd0019148 |  | verified | returns own member index (NM+0xb3381; on the host the host's index) (layout notes) |
| main+0x25af7c | 0xd0019148 |  | verified | reads *(*(NM)+0xb3348): 0 or block-desc bit 12 makes a visitor send ChangeBlock to the host instead of applying locally (read inside the block-change path on a visitor) |
| main+0x25dab8 | 0xd503237f |  | verified | (&actor id, kind) online, actor by id, vt+1144 owned -> queues a dirty mark (kind < 46) through 0x5345a0; kind 0x21 carries the travel vote (static code reading code read) |
| main+0x271360 | 0xd503237f |  | likely | (actor, &stream, &flags) common character record part: transform, mode; calls 0x2720bc, 0x272680, 0x276950; no gate at entry (static code reading read) |
| main+0x27eae0 | 0xd0019028 |  | verified | host member index (= NM+0xb3380) (described as that field in the ability-unlock notes) |
| main+0x27f958 | 0xd503237f |  | verified | character vt+0x478: is this actor driven on this process. Offline -> 1; GM+0x11 bit0 -> 1; owner (vt+0x468) 0xff -> IsHost 0xa40bc; else owner == NM+0xb3381 (static code reading re-read; one function; whether the resident vtable slot +0x478 is the same function is open) |
| main+0x282dc4 | 0xd503237f |  | verified | (actor handle, bits) posts a dirty mark to main+0x3561a20; returns at once unless online, not GameShare, actor found, host, and kind <= 0x27 (listing 0x282dc4..0x282f08) |
| main+0x289700 | 0xd503237f |  | verified | (PM, msg) creates and updates remote players / owned characters; returns 0 unless online (0x207b0) and GM+0x11 bit0 clear; no visitor test; msg u8 count +0x1b0, payload object +0x28 (static code reading read: unknown id (0x1000\|n) -> 0x289b40 in first free PM+0x38/+0x40/+0x48; applies when !IsMine and newer) |
| main+0x289d34 | 0xd503237f |  | verified | (player, &stream, &flags) applies the player part of a record; returns at once when IsMine (static code reading read; touches +0x37a8 block, +0x3e49, +0x53c0, held/tool bytes +0x5154/+0x5200/+0x520a, +0x5250 floats, R+0x1718432+slot*2) |
| main+0x28a594 | 0x97f6b44c | main+0x28a560 +0x34 | verified | call of the resident create/update chain inside CharacterHostReplication receive (static code reading) |
| main+0x28a908 | 0x3607e8c0 | main+0x28a560 +0x3a8 | verified | the single call of 0x28aae0 (resident create) inside the host-replication receive (static code reading) |
| main+0x28aae0 | 0xd503237f |  | verified | creates a resident from CharacterHostReplication (position 16 B, second vec -> 0x28d940); tests visitor first (0x28ab28); one caller 0x28a908 (static code reading gate scan) |
| main+0x293c00 | 0xd503237f |  | verified | (PM, slot): deletes the character whose net slot equals slot (via 0x28b760); called by the MemberDelete handler (loop over PM+0x30..+0x48) |
| main+0x293db8 | 0xd503237f |  | likely | (PM, leave) teardown deleting every player in PM+0x30..+0x48; used by the online teardown 0xbcbb0 (caller listing) |
| main+0x2a18e4 | 0xb0019628 |  | verified | (uuid*) 0xff for the null id, NM+0xb3381 for our own (Save+0x13d3a89), 0 for the record user id at Save+0x14c2a59, else later records (static code reading) |
| main+0x2ab898 | 0xd503237f |  | likely | consumes the 0x10 dirty mark of the talk component (calls 0x2ac320) (call walk beyond the select functions) |
| main+0x2ac320 | 0xd503237f |  | verified | talk component replication sender: sends talk walk timer (+0x8, as s16) when dirty byte+1 bit 6 and +0x10 when dirty byte+2 bit 0; picks Cloud/copy/own record base (pseudocode read whole) |
| main+0x2ad820 | 0xd503237f |  | verified | reader of the talk component replication; on stage 0x11 re-marks the actor dirty (0x282dc4 with 0x10) after its store (listing 0x2addb0..0x2adf70) |
| main+0x2cb584 | 0xd503237f |  | verified | drops the message when NM+0xb3348 is set and +0xb3349 clear; 0x30c69c sets +0xb3349 first (forced send) (listings) |
| main+0x2cb7ec | 0xd503237f |  | verified | (actor, sender idx, 0) owner write: off the host writes unconditionally; on the host passes only when owner == sender; handler of SyncCharacterOwnership 0x54c954 (static code reading f_71002cb7ec read) |
| main+0x2df830 | 0xd503237f |  | verified | chara serializer streaming +0x5216/+0x5217, +0x5218 and +0x19 byte under group bit 1; the travel vote rides it (static code reading code read) |
| main+0x303058 | 0xd503237f |  | verified | copies every NM slot record (state, area, bitsets) whole; unrolled over slots (shape from the site census) |
| main+0x3dcb00 | 0xb900011a | `Creature::WriteOnlinePlayerRecords` +0x700 | verified | store of the [0x35659f8] online per-player record pointer (store seen; record size not traced) |
| main+0x53dec8 | 0x528025a8 | `LinkPlay::BuildCreateParams` +0x488 | verified | writes the session version 301 into the Default block at +0xbc (immediate 0x12d store) |
| main+0x53df04 | 0x7100111f | `LinkPlay::BuildCreateParams` +0x4c4 | verified | compare of the participant count with 4: the upper clamp (the host cap of 4) (compare-with-4 then select; part of the clamp 2..4) |
| main+0x53df0c | 0x52800089 | `LinkPlay::BuildCreateParams` +0x4cc | verified | loads the constant 4 for the upper clamp of the session size (pairs with the compare at 0x53df04) |
| main+0x546190 | 0xd503237f |  | verified | MemberAdd handler; calls 0x535a04 and 0x214924 with the member slot. (MemberAdd delegate at 0x325c300 dispatches through 0x66aa84.) |
| main+0x548734 | 0x97f503f3 | `LinkPlay::EntityReplicationHandler` +0x28 | likely | slot-21 receive of CharacterOwnerReplication jumps here into 0x289700 (slot 21 0x54870c -> 0x548734) (HANDLERS-RE as cited) |
| main+0x5728b4 | 0xf9400660 | `Session::JoinSyncBagPiece` +0xf4 | verified | writer: loads the stream before writing the one-byte 'stored bag found' flag (byte at sp+0x1c); flag 0 -> only 1 byte sent (flag byte is 0 at entry, 1 when the lookup found an entry; the stream vtable +0x18 writes it) |
| main+0x5728d4 | 0x394073a8 | `Session::JoinSyncBagPiece` +0x114 | verified | re-reads the found flag from the stack; zero returns 1 so no bag entries follow (branch read in the disassembly) |
| main+0x572988 | 0x34000ae8 | `Session::JoinSyncBagPiece` +0x1c8 | verified | reader: branch on the flag byte just read (w8); zero skips applying a stored bag (cbz on the flag in the reader path) |
| main+0xe7c00c | 0xb0013728 |  | verified | session-manager states 0x19/0x1a: save, then wait, then start GameShare (0xe7c00c..0xe7c0d8) |
| main+0xe7c0c0 | 0x97c90be5 | main+0xe7c00c +0xb4 | verified | session-manager state 0x1a calls GameShareStart 0xbf054 once the save task and GM+0x3bb5e0 conditions pass (state table 0x283b3a2) |
| main+0xe7ce08 | 0xd503237f |  | verified | SM state 3 handler: hosting is up; runs the mask builder and sets GM+0x90 = 3 (classified mid-function by the address tool) (state table) |
| main+0xe7fbdc | 0xd0013708 |  | verified | SetSmErrorBit(n): SM+0x1a80 \|= 1 << n (n < 32) (short body inside a larger function range) |
| main+0x11336b8 | 0x9419d3ee | `Session::GameShareState1` +0xec | verified | guest window desc on the stack: u8 buffers, u32 format, u32 width, u32 height (literal 1920x1080), +0x10 native handle (static and live) |
| main+0x1ac60b4 | 0x943209f3 | `LinkPlay::LdnWorker` +0x294 | verified | CreateNetwork call: config {IntentId, channel 0, NodeCountMax = (u8) job+0x10, version} (argument setup before the call; security/user configs come from fixed tables) |


### Functions: Online layer and replication

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Online::JoinWithCode` | main+0x536cd4 | verified | seen in a live visitor run |
| `Online::IsNetOnline` | main+0x537844 | likely | named as the getter of that field |
| `Online::RaiseNoUserIdErrorB` | main+0x5386a0 | verified | result constant built here |
| `Online::GetCachedUserId` | main+0x538818 | verified | caller count from cross references |
| `Online::GetCachedUserIdAlt` | main+0x538840 | verified | reads the same slot |
| `Online::GetOwnOnlineUserId` | main+0x541298 | verified | calls the id parser 0x1633460; used by the completion callback |
| `Online::RefreshCachedUserId` | main+0x5454ec | verified | read in code |
| `Resident::HandleChallengeProgress` | main+0x54fbc0 | verified | read in the code |
| `Resident::ChallengeSendToHost` | main+0x633150 | verified | build and send call read; message name by handler pairing |
| `Online::GetRejectSameUserIdName` | main+0x66a838 | verified | string getter registered with the error type table |
| `Online::GetRejectSameUserIdCode` | main+0x66a844 | verified | returns the immediate; no constant of the full code is built elsewhere |
| `Online::KtglResultName` | main+0x66a970 | verified | read in code |
| `Online::KtglResultCode` | main+0x66a97c | verified | read in code |
| `Online::OnSessionClosed` | main+0x66aa40 | verified | delegate 0x325c2e0 |
| `Online::MemberDeleteDispatch` | main+0x66aa9c | verified | delegate 0x325c320 |
| `Online::UserIdFetchDone` | main+0x6925bc | verified | read in code |
| `Online::OnlineErrorDelegateHandler` | main+0x69309c | verified | vtable row and call |
| `Online::QueueOnlineErrorReport` | main+0x1138c04 | verified | called after the error message is formatted |
| `Online::MapValueSetTimestamp` | main+0x130b75c | verified | used by the MetaData writers |
| `Online::MapValueSetBool` | main+0x130bd40 | verified | used by the MetaData writers |
| `Online::ParseUserResourceName` | main+0x133e1c0 | verified | collection words compared exactly |
| `Online::ParseUserResourceNameChecked` | main+0x133e4b0 | verified | wrapper |
| `Online::BuildUserResourceName` | main+0x133e7e0 | verified | read in code |
| `Online::RegisterErrorDetailType` | main+0x13424c0 | verified | read in code |
| `Online::ParseErrorDetail` | main+0x13432a0 | verified | read in code |
| `Online::ChannelCreateCallInternal` | main+0x1415f60 | verified | call chain |
| `Online::ChannelCreateCall` | main+0x1416330 | verified | every stub reaches it through channel vtable +0x18 |
| `Online::CallHookPerformOpsThunk` | main+0x141634c | verified | vtable read |
| `Online::ChannelGetState` | main+0x1416394 | verified | vtable read |
| `Online::ChannelWaitForStateChange` | main+0x141641c | verified | vtable read |
| `Online::GrpcCoreStartBatch` | main+0x141c7a0 | verified | read in code |
| `Online::GrpcCoreStartBatchZeroOps` | main+0x141c9f0 | verified | read in code |
| `Online::CoreCodegenStartBatch` | main+0x1624f54 | verified | 93 call sites |
| `Online::ClientContextInit` | main+0x162524c | verified | read in code |
| `Online::ClientContextAddMetadata` | main+0x16257cc | verified | read in code |
| `Online::ResultToNnResult` | main+0x1631d40 | verified | read in code |
| `Online::LogOnlineResult` | main+0x1632760 | verified | read in code |
| `Online::ParseUserId` | main+0x1633460 | verified | read in code; a malformed id kept the invalid cached value |
| `Online::FormatUserId` | main+0x1634d90 | verified | read in code |
| `Online::GetClientUserIdString` | main+0x1641a3c | verified | used by create step 1 |
| `Online::GrpcFillOps` | main+0x167a12c | verified | op layout read here |
| `Online::GrpcClientStatusOp` | main+0x167c480 | verified | read in code |
| `Online::MapValueSetInt` | main+0x169da44 | verified | used by the MetaData writers |
| `Online::MapValueSetString` | main+0x169da48 | verified | used by the MetaData writers |
| `Online::AttachBytesToDocument` | main+0x169da4c | verified | read in code |
| `Online::CommitDocumentsCall` | main+0x169db70 | likely | identity inferred from call chain and live traffic |
| `Online::GetDocumentCallBlocking` | main+0x169dff0 | verified | read in code |
| `Online::DocumentCommitPath` | main+0x169e5b0 | verified | call chain |
| `Online::CreateDocumentShortAliasCall` | main+0x169e7c8 | verified | read in code and seen in a live run |
| `Online::GetDocumentCallImpl` | main+0x16a0af8 | verified | call chain |
| `Online::CreateDocumentShortAliasImpl` | main+0x16a59c4 | verified | call chain |
| `Online::MakeDocumentReference` | main+0x16af700 | verified | read in code |
| `Online::OpenWriteBatch` | main+0x16af874 | verified | read in code |
| `Online::GetDocumentShortAliasCall` | main+0x16af880 | verified | called by create step 1 in visit mode |
| `Online::DocumentAttachmentOpNoData` | main+0x16b5048 | likely | call site only |
| `Online::AttachmentUploader` | main+0x16b6488 | verified | string tag and call chain; live run showed one plain PUT of the whole body |
| `Online::HttpUploadStepA` | main+0x16c21f0 | verified | header strings referenced |
| `Online::HttpUploadStepB` | main+0x16c2700 | verified | header strings referenced |
| `Online::HttpUploadStepC` | main+0x16c2c20 | verified | header strings referenced |
| `Online::HttpUploadStepD` | main+0x16cc630 | verified | header strings referenced |
| `Online::ParseDocumentShortAliasName` | main+0x16ce560 | verified | seen in a live run (abort without the scopes segment) |
| `Online::BuildTenantCurrentPrefix` | main+0x16ceba0 | verified | read in code |
| `Online::BuildDocumentShortAliasName` | main+0x16ced60 | likely | read in code; an earlier reading omitted the scopes segment |
| `Online::OnlineLoginStep` | main+0x1ac34c0 | likely | table position; role likely |
| `Online::StartLdnWorker` | main+0x1ac42a0 | verified | thread creation read |
| `Online::AdHocDeviceUpTask` | main+0x1ac4660 | verified | call chain read |
| `Online::LdnWorkerThread` | main+0x1ac59a0 | verified | thread started in fn 0x1ac42a0 at 0x1ac45e0; call chain read |
| `Online::BuildLdnJob` | main+0x1ac6f60 | verified | callers walked back |
| `Online::LdnScan` | main+0x1ac9370 | verified | call arguments read |
| `Online::RecursiveNetHelper` | main+0x1adbd20 | verified | call graph |
| `Online::KtglErrorCodeString` | main+0x1af9ec4 | verified | read in code |
| `Online::FormatKtglErrorMessage` | main+0x1afa060 | verified | read in code |
| `Online::KtglOnlineDocumentLayer` | main+0x1b234a8 | verified | strings and call |
| `Online::KtglTransactionRetry` | main+0x1b2dcc0 | verified | read in code |
| `Online::LdnClearAdvertiseData` | main+0x1b54c10 | verified | call read |
| `Online::LdnGetNetworkInfo` | main+0x1b553dc | verified | calls and store read |
| `Online::OnlineJoinReply` | main+0x1b68440 | verified | only online producer of that error besides the LDN wrapper |
| `Online::KtglP2pUpdate` | main+0x1b9a0c0 | verified | static code reading; no constant near 5.7 s found |
| `Online::OnlineShowError` | main+0x1bba6f4 | likely | contains 0x1bba7a0 |
| `Online::ReportKtglError` | main+0x1bba7a0 | likely | called from error sites |
| `Online::KtglOnlineUpdate` | main+0x1bbfa28 | likely | static code reading |
| `Online::ShowOnlineErrorNumber` | main+0x1bce544 | verified | formula read in the listing and checked with two codes |
| `Online::CreateGameSessionTask` | main+0x1bf3f80 | verified | read in code; empty ticket name aborted in a live run |
| `Online::BuildTrackTicketRequest` | main+0x1bf9dc0 | verified | read in code |
| `Online::ParseCreationTicketNameChecked` | main+0x1c2a390 | verified | read in code |
| `Online::ParseCreationTicketName` | main+0x1c2a3e0 | verified | empty-name abort seen in a live run |
| `Online::ParseMatchUserSessionName` | main+0x1c2a800 | verified | read in code |
| `Online::ParseMatchUserSessionNameChecked` | main+0x1c2ac20 | verified | wrapper |
| `Online::ParseMatchmakingTicketNameChecked` | main+0x1c2ae70 | verified | wrapper |
| `Online::ParseMatchmakingTicketName` | main+0x1c2aec0 | verified | read in code |
| `Online::ParseGameSessionName` | main+0x1c2b2e0 | verified | read in code |
| `Online::ParseGameSessionNameChecked` | main+0x1c2b5d0 | verified | wrapper |
| `Online::BuildSearchConfigName` | main+0x1c2b780 | likely | read in code |
| `Online::BuildMatchmakingConfigName` | main+0x1c2b940 | likely | read in code |
| `Online::BuildCreationTicketName` | main+0x1c2bb00 | verified | read in code |
| `Online::BuildGameSessionName` | main+0x1c2be80 | verified | read in code |
| `Online::ConvertUserDefinition` | main+0x1c2c040 | verified | read in code |
| `Online::MatchmakingStubInit` | main+0x1c3efdc | verified | read in code |
| `Online::ConvertMatchedUserSession` | main+0x1c9f1d8 | verified | read in code |
| `Online::ConvertSucceededTicket` | main+0x1c9f340 | verified | read in code |
| `Online::ConvertGameSession` | main+0x1ca00c0 | verified | read in code |
| `Online::ConvertMatchUserSession` | main+0x1ca052c | verified | read in code |
| `Online::SessionConnectWait` | main+0x1ca2ec8 | likely | read in code and fits live runs; exact condition not bisected |
| `Online::SessionConnectTask` | main+0x1ca2fa4 | verified | error strings referenced |
| `Online::SessionConnect` | main+0x1ca2fc4 | likely | read in code; live runs delivered it from the store first |
| `Online::SessionTokenRequestSite` | main+0x1ca792c | verified | one request site per RPC |
| `Online::RpcCallHelper` | main+0x1ca8118 | verified | one request site per RPC, same pattern |
| `Online::SessionRefreshRequestSite` | main+0x1cac64c | likely | one request site per RPC |
| `Online::SessionRefreshResponseSite` | main+0x1cac940 | likely | constructs the response |
| `Online::ParseSessionRelativeName` | main+0x1cd12a0 | likely | read in code; one note called it a builder |
| `Online::ParseSessionDocName` | main+0x1cd15e0 | verified | read in code |
| `Online::BuildSessionName` | main+0x1cd1830 | verified | read in code |
| `Online::BuildSessionDocName` | main+0x1cd19b0 | verified | read in code |
| `Online::BuildSessionTargetName` | main+0x1cd1b30 | verified | read in code |
| `Online::BuildSessionDefermentName` | main+0x1cd1cf0 | verified | read in code |
| `Online::SessionStubInit` | main+0x1cd1ef8 | verified | read in code |
| `Online::SessionStubPrepareAsync` | main+0x1cd3364 | verified | read in code (traced for GetDocument) |
| `Online::KeepSessionRawSlot34` | main+0x1cd6098 | likely | vtable slot read |
| `Online::KeepSessionStreamCallback` | main+0x1cd60f4 | likely | call chain |
| `Online::KeepSessionRawSlot35` | main+0x1cd61b4 | likely | vtable slot read |
| `Online::KeepSessionRawSlot36` | main+0x1cd624c | likely | vtable slot read |
| `Online::ClientAsyncCallInit` | main+0x1ce12dc | verified | called from PrepareAsync |
| `Online::KeepSessionStreamTarget` | main+0x1cfdeb0 | likely | call chain |
| `Online::BeginTransactionRequestSite` | main+0x1d07f54 | verified | one request site per RPC |
| `Online::BeginTransactionResponseSite` | main+0x1d082a0 | verified | constructs the response class |
| `Online::RollbackTransactionRequestSite` | main+0x1d0bf80 | verified | one request site per RPC |
| `Online::RollbackTransactionResponseSite` | main+0x1d0c280 | verified | constructs the response |
| `Online::CommitTransactionRequestSite` | main+0x1d0f6e0 | verified | one request site per RPC |
| `Online::CommitTransactionResponseSite` | main+0x1d0f9e0 | verified | constructs the response class |
| `Online::KeepSessionRequestSiteA` | main+0x1d18494 | likely | one of two request sites |
| `Online::KeepSessionRequestSiteB` | main+0x1d210ac | likely | one of two request sites |
| `Online::KeepSessionResponseSiteB` | main+0x1d22868 | likely | constructs the stream response class |
| `Online::RegisterSessionTarget` | main+0x1d270f0 | verified | read in code |
| `Online::GetDocumentRequestSite` | main+0x1d27e94 | verified | traced end to end |
| `Online::BuildRpcOperation` | main+0x1d281c0 | verified | traced for GetDocument; same template for other unary RPCs |
| `Online::StoreRpcFinalResult` | main+0x1d29a6c | verified | read in code |
| `Online::RpcTaskBuilderA` | main+0x1d2ac30 | verified | read in code |
| `Online::RpcTaskBuilderB` | main+0x1d2ad94 | verified | read in code |
| `Online::RpcFiberCoordinator` | main+0x1d2b0bc | verified | read in code |
| `Online::RpcCoordinatorThunk` | main+0x1d2b700 | verified | vtable slot read |
| `Online::RpcRetryLoop` | main+0x1d2b8c0 | verified | read in code (traced for GetDocument) |
| `Online::MoveRpcResultToStatus` | main+0x1d2bc88 | verified | read in code |
| `Online::RpcRetryDecision` | main+0x1d2be20 | verified | read in code |
| `Online::ListDocumentsRequestSite` | main+0x1d2d248 | verified | one request site per RPC |
| `Online::ListDocumentsResponseSite` | main+0x1d2d5c0 | verified | constructs the response |
| `Online::WriteDocumentsRequestSite` | main+0x1d33fbc | verified | one request site per RPC |
| `Online::WriteDocumentsResponseSite` | main+0x1d342a0 | verified | constructs the response |
| `Online::WriteParticipantDocument` | main+0x1d41dc0 | verified | read in code; live run showed the write and its transforms |
| `Online::P2pStartupTask` | main+0x1d45f40 | verified | read in code; a lone host passes it with no peer |
| `Online::ReadParticipantTransformResult` | main+0x1d4a4f8 | verified | read in code |
| `Online::WriteParticipantHelper` | main+0x1d4b540 | verified | call chain |
| `Online::BuildParticipantDocName` | main+0x1d4b5ec | verified | read in code |
| `Online::ReadMailboxDocument` | main+0x1d4b7dc | verified | read in code |
| `Online::BuildMailboxDocName` | main+0x1d4baf0 | verified | read in code |
| `Online::ReadSessionDataDocument` | main+0x1d4bfec | verified | read in code |
| `Online::SessionCollectionWordUs` | main+0x1d4c160 | verified | read in code |
| `Online::BuildOwnUserSessionDocName` | main+0x1d4c16c | verified | read in code |
| `Online::ReadUserSessionDocument` | main+0x1d4c2bc | verified | read in code |

### Globals: Online layer and replication

| Name | At | Sure | Evidence |
|---|---|---|---|
| `StatusToNnResultTable` | main+0x28b50f4 | verified | read in code; NOT_FOUND maps to 2321-1536 |
| `StatusDetailsTrailerKey` | main+0x28b722f | verified | string referenced by the client status op |
| `SessionClosedDelegate` | main+0x325c2e0 | verified | vtable rows and event hash |
| `MemberAddDelegate` | main+0x325c300 | verified | vtable rows and event hash |
| `MemberDeleteDelegate` | main+0x325c320 | verified | vtable rows and event hash |
| `ChangeHostDelegate` | main+0x325c340 | verified | vtable rows and event hash |
| `OnlineErrorDelegate` | main+0x325d8a8 | verified | vtable row |
| `ErrorDetailVtable` | main+0x3351020 | verified | read in code |
| `GrpcChannelVtable` | main+0x3353ac8 | verified | read in code |
| `GrpcChannelCallHookVtable` | main+0x3353b28 | verified | read in code |
| `GrpcCoreCodegenVtable` | main+0x3385900 | verified | callee and argument shapes |
| `SessionStubVtable` | main+0x33d81b8 | verified | read in code |
| `SessionStubAsyncVtable` | main+0x33d8300 | verified | read in code |
| `KeepSessionStreamVtable` | main+0x33d9428 | likely | read in code |
| `GrpcCoreCodegenGot` | main+0x34a93a0 | verified | read in code |
| `OnlineJobTable` | main+0x34b1a40 | likely | table read in the image; roles likely |
| `OnlineResultMapKeys` | main+0x34c9b20 | verified | table read |
| `SessionRpcNameTable` | main+0x34cb0b0 | verified | table read |
| `InvalidUserIdValue` | main+0x3567868 | verified | the invalid check compares against it |
| `GrpcCoreCodegenInterface` | main+0x36d5b78 | verified | read through the GOT by 93 sites |

### Fields: Online layer and replication

| Name | At | Sure | Evidence |
|---|---|---|---|
| `GameMgr.poll_state` | +0x4d25b4 (4 bytes) | likely | read in 0xf5ea78 |
| `NetMgr.online` | +0xadde8 (1 bytes) | likely | gates of the Internet requests |
| `NetMgr.internet_session` | +0xb330b (1 bytes) | likely | StartHosting copy and 0x53da40 |
| `NetMgr.host_member_index` | +0xb3380 (1 bytes) | verified | used by the line-up and ability host select |
| `NetMgr.own_member_index` | +0xb3381 (1 bytes) | verified | character creation and user-id getter |
| `NetMgr.engine_status` | +0xb33c8 (4 bytes) | likely | status map reading |
| `OnlineMgr.cached_user_id` | +0xb33cd (17 bytes) | verified | written by 0x6925bc and 0x5454ec, read by 46 callers and the create code |

### Hook sites: Online layer and replication

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x231df8 | 0xd503237f |  | verified | arms RETURN_FROM_BG self-disconnect 6 only when the user clock changed while out of focus (checks the clock difference and several GM conditions before arming) |
| main+0x69454c | 0xd503237f |  | likely | record sender (rep, peer): walks the dirty list at rep+0x10ad70/+0x10ad74 from the peer cursor, compares per-peer version bytes, kind 8 -> 0x637988, up to 64 records / 0x442 bytes per message (static code reading of the loop; version semantics likely) |
| main+0x16cda74 | 0xd503237f |  | likely | attachment reader callback: reads in 0x10000-byte blocks; contains a 0x4000 size threshold (inline vs upload decision undecided) (read in code; 1.5 MB+ islands always went through the upload path) |
| main+0x1d1ae58 | 0xd503237f |  | likely | KeepUserSession response site (one of two: 0x1d1ae58, 0x1d22868) (constructs the stream response class) |
| main+0x1d2b7f0 | 0xd503237f | `Online::RpcCoordinatorThunk` +0xf0 | likely | middle step between the coordinator thunk and the retry loop 0x1d2b8c0 (call chain) |


### Functions: Shared islands

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Session::IsCloudIslandSession` | main+0x3e2a90 | verified | 0x241968 copies the trip request +0x58 into GM+0x28; the two trips to stage 0x11 write 2; all 24 kind-2 rows read |
| `Event::CbCloudIslandMark` | main+0x4afca4 | likely | callback body read by an assistant pass |
| `CloudIsland::SaveIslandCallerA` | main+0x537e40 | likely | direct caller; see island upload timing note |
| `CloudIsland::SaveTagDataCallerA` | main+0x537e68 | likely | direct caller; not traced |
| `Session::GetCloudIslandOwnerId` | main+0x5389c4 | likely | read in the placement/gimmick gates; that it is the island owner is likely, not checked against a caller |
| `CloudIsland::ReadJoinDocuments` | main+0x542c60 | likely | call targets listed; not traced in detail |
| `CloudIsland::CreateIslandService` | main+0x543104 | verified | read in code; live run confirmed order and result checks |
| `CloudIsland::VisitIslandByShortId` | main+0x543248 | likely | not traced in detail |
| `CloudIsland::CommitNewIsland` | main+0x543990 | verified | read in code; the StageData op clearing the attachment is likely |
| `CloudIsland::UploadIslandData` | main+0x544fec | verified | read in code; deflate init seen; runs periodically in a live run |
| `CloudIsland::TagDataAccess` | main+0x5451b0 | guess | seen only as a callee of 0x5a7940 whose buffer is copied into the directory |
| `CloudIsland::CloudStageInit` | main+0x575770 | verified | constructor-shaped; stores the name strings; all island document code sits in 0x575770..0x57cb24 |
| `CloudIsland::ResolveOwnerMetaName` | main+0x575948 | verified | read in code; empty own id raises the missing-user-id result; visit mode branches on status 0 / 5 / other |
| `CloudIsland::LoadOrCreateMetaData` | main+0x575df4 | verified | read in code and seen in a live run; branches only on the status code |
| `CloudIsland::LoadOrCreatePassword` | main+0x5774ec | verified | read in code; live run showed GetDocument then CommitDocuments with one field |
| `CloudIsland::EnsureShortAlias` | main+0x577d10 | verified | read in code and live run (alias create then a MetaData commit with one masked key) |
| `CloudIsland::ParseMetaData` | main+0x578730 | verified | an OK reply with an empty body was treated as found-but-unparsable and ended in an SDK abort |
| `CloudIsland::WriteDefaultMetaData` | main+0x578910 | likely | call chain read; CommitDocuments identity is likely |
| `CloudIsland::BuildOrParseMetaPath` | main+0x578d80 | verified | read in code; also references the short-code alphabet |
| `CloudIsland::ReportCreateError` | main+0x5790d8 | verified | read in code |
| `CloudIsland::VisitByShortIdWorker` | main+0x5798a4 | likely | called by 0x543248; not traced in detail |
| `CloudIsland::AccessSessionIdData` | main+0x57a3a0 | likely | key string referenced; not traced further |
| `CloudIsland::AccessSessionIdWithPassword` | main+0x57aa9c | likely | key strings referenced; not traced further |
| `CloudIsland::AccessForTourismKey` | main+0x57b094 | likely | key string referenced |
| `CloudIsland::CommitIslandAttachment` | main+0x57bbcc | verified | read in code; live run showed an upload then CommitDocuments with import_attachment |
| `CloudIsland::AccessTagDataTourism` | main+0x57c694 | likely | key string referenced; callers found |
| `CloudIsland::SaveIslandCallerB` | main+0x5a7718 | likely | direct caller; not traced |
| `CloudIsland::SetCloudIslandFlagBit0` | main+0x5bd8fc | verified | read in the code; sibling 0x5bda9c sets bit1 at W+0xf9317c+id |
| `CloudIsland::SetCloudIslandFlagBit1` | main+0x5bda9c | verified | read in the code, twin of 0x5bd8fc |
| `Session::GetCloudOwnerUuid` | main+0x9b9d50 | likely | hand pass of the kind-2 rows |
| `CloudIsland::ReplaceDocNameTail` | main+0x1131b60 | verified | called with public/MetaData and private/PasswordData |

### Fields: Shared islands

| Name | At | Sure | Evidence |
|---|---|---|---|
| `CloudStage.data_buffer_size` | +0x8 (8 bytes) | likely | read in constructor; buffer size not a limit on the island |
| `CloudStage.doc_name_ptrs` | +0x80020 (48 bytes) | verified | stored by the constructor |
| `CloudStage.owner_meta_name` | +0x80050 (128 bytes) | verified | formatted by 0x575948, tail replaced by 0x1131b60 |
| `CloudStage.visit_short_id` | +0x80188 (8 bytes) | likely | read by 0x575948 in visit mode |
| `CloudStage.own_island_mode` | +0x80198 (1 bytes) | likely | set by 0x543104, read by 0x575948 |
| `CloudStage.owner_id` | +0x8019a (17 bytes) | verified | written by 0x578d80 |
| `GameMgr.session_kind` | +0x28 (4 bytes) | verified | 0x241968 ldp/stp; kind 2 writers 0xe7d2d4 and 0x4aca80 |
| `Save.cloud_stage_block` | +0xa516a8 (8128576 bytes) | verified | serializer chain |
| `Save.cloud_common_container` | +0xa516b0 (5512840 bytes) | verified | container serializers compared |
| `Save.talk_records_cloud` | +0xae5138 (58800 bytes) | verified | container offsets |
| `Save.cloud_owner_stage_clear_flag` | +0xf93138 (4 bytes) | verified | 0xb12a0 |
| `Save.cloud_location_name` | +0xf9313c (64 bytes) | verified | 0x570bfc |
| `Save.cloud_user_player_data` | +0xfd6edc (5200 bytes) | verified | 0x57e718 |

### Hook sites: Shared islands

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x1ab1a0 | 0x94174ec4 | main+0x1aadfc +0x3a4 | likely | island-owner use restriction (cached user id == owner id); a Cloud-only concept; 0x1ab3e0 is the twin (hand pass, consistent with session kind 2 = own island) |
| main+0x4accfc | 0x3940614a |  | likely | inline stage 0x11 test; reads the Cloud challenge shop info table R+0xf9317c and sets common flags bit 26 (census note; base missed by the tracker) |
| main+0x54f41c | 0x94115724 | `Session::HandleIslandCommand` +0x74 | likely | a site inside 0x54f3a8, the island-command handler (function-start table) |
| main+0x859c1c | 0x39406115 |  | likely | placement/gimmick handler Cloud arm: user id compared with owner id; non-owner refused (also 0x85e6a4 sends a notice/request, 0x85f30c, 0x85f5e0, 0x876b30, 0x878f68; predicates 0x808ecc, 0x87733c) (hand read of the six handlers) |


### Functions: Title screen

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Ui::SetPaneFromTableId` | main+0xa7cb48 | verified | read statically |
| `Input::BindDirectionInput` | main+0xa85920 | verified | read statically |
| `Title::GetTitleResult` | main+0xa88214 | verified | listing |
| `Title::TitleSetInput` | main+0xa88274 | verified | listing |

### Globals: Title screen

| Name | At | Sure | Evidence |
|---|---|---|---|
| `TitleStateTable` | main+0x283c20a | verified | read by the title per-frame function |
| `TitleScreenVtable` | main+0x3338bd8 | likely | class table |
| `TitleVtableSlotShowKeyGuide` | main+0x3338c18 | verified | read statically |
| `TitleVtablePtr` | main+0x34a4b18 | verified | read statically |

### Hook sites: Title screen

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x240ca4 | 0x943be9ef |  | verified | departure sequence can submit title mode 1 here (0x240af8..0x240ca4) |
| main+0x244a80 | 0xd503237f |  | verified | boot sequence update: logos / fades / save probes; at state 0x10 files the load sequence 0x113b490(tm, 1, {boot+0x35, ...}); enter 0x244994 sets +0x36 = param 0 > 0 and clears +0x30 / +0x35 / +0x37 (static code reading) |
| main+0x244f10 | 0xb9403008 |  | verified | every boot-sequence frame sets flags in boot+0x30: system data load 0x245324 -> 0x20 (error 0x100); probe 1 0x241d78(saveMgr, req, 0) -> 0x10, task error (saveMgr+0xb8 -> +0x608) -> 0x400, done 0x80; probe 2 0x241d78(.., 1) -> 8, error 0x200, done 0x40; boot state 9 copies 0x400 into boot+0x35 (listing) |
| main+0x2454ac | 0xd503237f |  | verified | seq+0x45 = param 0 > 0 (boot's no-save flag); seq+0x38..+0x42 = local date/time (0x1128d9c / 0x1129004 / 0x1128e7c; year >= 1970); without +0x45 starts the title fade and BGM (0xa9fcc4, 0x9102e0, 0x8d575c) (static code reading) |
| main+0x245740 | 0xd503237f |  | verified | save load sequence update (vtable 0x322ef08 slot 4), state in seq+0xc: 0 start (year >= 2061 -> state 0xc; seq+0x45 set -> state 0xa result 0), 1 wait resources, 2 submit load (0x5a8748), 3 wait (ok -> 4; error -> seq+0x10 = 2 -> 0xa), 4 open title (0x10ff380, 0xa880c8, input off, 0x2001a0), 5..6 fade in and input on, 7 poll 0xa88214 into seq+0x10 until 0..3, 8 input off and fade out, 9 close title (0xa881b8); res... |
| main+0x245a24 | 0x942109fc | main+0x245740 +0x2e4 | verified | state 7: the only call to the title result getter 0xa88214 (result stored in seq+0x10) (callers) |
| main+0x245c18 | 0x39428108 | main+0x245740 +0x4d8 | verified | state 9 reads Save+0xa0 bit 1 (the did-not-disconnect flag) into seq+0x44 (0x245c10..0x245c20) (listing) |
| main+0x245c1c | 0x53010508 | main+0x245740 +0x4dc | verified | ubfx w8,w8,#1,#1: extracts Save+0xa0 bit 1 just before 0x245c20 stores seq+0x44 (listing) |
| main+0x245c80 | 0x943bd604 | main+0x245740 +0x540 | verified | state 0xa with result 2: calls 0x113b490(tm, 0, {1, ..}) = re-runs the boot sequence with boot+0x36 = 1 (listing) |
| main+0xf6f124 | 0xd503237f |  | verified | title screen constructor; vtable via PTR 0x34a4b18 (+0x10); +0x8 state (0xa67df4 set, 0xa67de4 test), +0x30 pane holder, +0x68 text handler, +0x78 input bindings (read statically) |
| main+0xf6f21c | 0xd503237f |  | verified | binds title inputs on +0x78: 0xa85920(.., 0xe6/0xe7/0xe8, 7, cb, 2, 0x1c16) for directions, 0xa85ab0 for actions 7 (A), 8 (B), 0xb, 0xc, 0x80 ((-) settings); callbacks PTR 0x34a4b20..b48 (read statically) |
| main+0xf6f47c | 0xd503237f |  | verified | fills the title layout: photos via 0xf6f580 (slots 5/8/0xb), slots 0x13 and 0x15 pictures from table ids 0x209 / 0x20a via 0xa7cb48, version text in slot 0x16 (text 0x24b) (read statically) |
| main+0xf6f580 | 0xd503237f |  | verified | title layout fill: logo/press pictures slots 0x13/0x15 (0xa7cb48 ids 0x209/0x20a), version slot 0x16 text 0x24b (static read) |
| main+0xf6fb2c | 0xd503237f |  | verified | title vtable slot (0x3338c18): sets +0xa4 = 1, calls 0xf707a0, then 0xe60be4(mgr, player, 0x98 = 152, 0, 0); else hides via 0xe577e4 (runtime text probe chain through 0xf6fb84) |
| main+0xf6fba8 | 0xd503237f |  | verified | (obj, state) sets +0xa4 = state, calls 0xf707a0 (enter), shows key guide 152 on state 1 and hides it otherwise (static code reading) |
| main+0xf6fc28 | 0x14000006 |  | likely | next title vtable slot (0x3338c20): per-frame state machine (only a raw disassembly was read; no static code reading function there) |
| main+0xf6fc40 | 0xd503237f |  | verified | title per-frame state machine; case 0xf6fcf0 asks the per-language name (same 3 writes as the name entry) then goes to state 7; cancel paths zero both slots (stores read at 0xf6fdf0..0xf6fe64, 0xf6fec0, 0xf70570, 0xf7062c) |
| main+0xf6fdf0 | 0x94070644 | main+0xf6fc40 +0x1b0 | likely | a site inside 0xf6fc40 (title screen code, earlier listed as a function) (function-start table) |
| main+0xf71250 | 0xd503237f |  | verified | builds, for each language, whether its 0x20-byte name slot holds a name and its language word < 9; true for the current language means no name needed (read; used by the title A handler 0xf714ac) |
| main+0xf714ac | 0x3942e008 |  | verified | action 7 (A) callback (0xf6f3b4 -> 0xf714ac, bound via 0xa85ab0 as 0x34a4b28): needs title+0xb8 and state +0xa4 == 1; sets state 5 (name entry) when 0xf71250() is true (current language's name empty), else state 2; state 2 ends with +0xa4 = 0xc, +0xa8 = 1 (continue) (listing) |
| main+0xf71550 | 0x3942e008 |  | verified | callback 0x34a4b20 = 0xf6f3b0 -> 0xf71550 (via 0xa85920, actions 0xe6/0xe7/0xe8/7): acts only when title+0xb8 and state 1 and the backup date Save+0x13d3a9a is set and not 1970-01-01 09:00: enters title state 9 (backup found text table 2324 0x9c), then 0xa (text 0x9f), 0xb (0x5a8a34(saveMgr,1,0) restore); not the continue path (listing; returns 1 when it acts) |
| main+0xfb94b8 | 0x940607ea |  | verified | title trip: submits mode 4 after storing type 2 / kind -1 (0xfb9490..0xfb94a0); kind -1 skips the departure save step (0xfb9438..0xfb94c4; 0x240674..0x240680) |


### Functions: Settings

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Settings::ReturnsOne` | main+0xa9204 | verified | read statically |
| `Save::SaveOptionsCtor` | main+0x5ae990 | verified | read statically |
| `Settings::IslandNameEntry` | main+0xe7dc00 | likely | call site inspection |
| `Settings::OptionGetSet` | main+0xe81b3c | verified | read statically |
| `Settings::GetOptionRecord` | main+0xe827c4 | verified | read statically |
| `Ui::SetTabBarTitle` | main+0xeb1b40 | verified | read statically |
| `Settings::OptionsScreenCtor` | main+0x100573c | verified | vtable layout read statically |
| `Settings::OptionsSetup` | main+0x10059d0 | verified | read statically |
| `Settings::OptionsFrame` | main+0x1005bb4 | verified | read statically |
| `Settings::OptionsOpen` | main+0x1006628 | verified | read statically |
| `Settings::BuildOptionRows` | main+0x1006d00 | verified | read in the code |
| `Settings::OptionsBuildRowList` | main+0x10070e0 | verified | read statically |
| `Settings::OptionsRebuildVisibleRows` | main+0x1007380 | verified | read statically |
| `Settings::OptionsTeardownA` | main+0x1008044 | likely | vtable |
| `Settings::OptionsScreenTeardownB` | main+0x100807c | likely | class slot notes |
| `Settings::OptionsKeyGuideRefresh` | main+0x1008728 | likely | caller 0x100de9c |
| `Settings::OptionsEditCloudIslandName` | main+0x1008a00 | likely | call site inspection |
| `Settings::OptionsCommitOrRevert` | main+0x10092a0 | verified | read statically |
| `Settings::OptionsResetToDefault` | main+0x1009c60 | verified | read statically |
| `Settings::IsSettingsRowLocked` | main+0x100a228 | verified | listing |
| `Settings::IsSettingsModeLocked` | main+0x100a240 | verified | listing; callers via 0x100a228: 0x1007380, 0x1008728, 0x100b7f4, 0x101243c, 0x1013d50 |
| `Settings::OptionsRowStateByte` | main+0x100a3c4 | verified | values: 1 normal, 2 greyed, 3 hidden for groups 0xb / 0xc; +9 unused here |
| `Settings::OptionsDrawRow` | main+0x100af00 | verified | read statically |
| `Settings::OptionsStoreValue` | main+0x100b920 | verified | read statically |
| `Settings::OptionsButtonRowPressed` | main+0x100d884 | verified | read statically |
| `Settings::OptionsPreviousTab` | main+0x100de9c | verified | read statically |
| `Settings::OptionsNextTab` | main+0x100e084 | verified | read statically |
| `Settings::OptionsCreateRowWidget` | main+0x100e87c | verified | read statically |
| `Settings::OptionsSliderDraw` | main+0x100f0a0 | verified | read statically |
| `Settings::OptionsChoiceValueNames` | main+0x100fce0 | verified | read statically |
| `Settings::OptionsParent61Open` | main+0x1010d60 | verified | read statically |
| `Settings::OptionsParent61BuildTabBar` | main+0x10114a0 | verified | read statically |
| `Settings::OptionsInPlayParentCtor` | main+0x1012998 | verified | class table |
| `Settings::OptionsParent62Frame` | main+0x1012b1c | verified | read statically; the save-trigger identification is likely |
| `Settings::OptionsParent62BuildTabBar` | main+0x101315c | verified | read statically |
| `Settings::SortOptionRows` | main+0x10c9740 | verified | called by the row list builder |

### Globals: Settings

| Name | At | Sure | Evidence |
|---|---|---|---|
| `OptionsTabToGroupTable` | main+0x283e37c | verified | read statically |
| `OptionsTabToGroupTableCat3` | main+0x283e37f | verified | read statically |
| `OptionsScreenVtable` | main+0x333c130 | verified | slots listed in the ctor note |
| `OptionsInPlayParentVtable` | main+0x333c400 | verified | class table |
| `OptionsChoiceValueNameTable` | main+0x3340520 | verified | entries: 0x2807df8 on/off, 0x2807e40 yes/no, 0x283e42c fast/normal/slow, 0x283e426 close/normal/far, 0x283e414 off/plus/dot, 0x283e41a hidden/square/round, 0x2807ef8 hold/toggle, 0x283e420 two/three/four |
| `GameLanguage` | main+0x36ca680 | verified | order agreed by three independent tables; name keyboard max is 12 chars for languages 1..5 |

### Fields: Settings

| Name | At | Sure | Evidence |
|---|---|---|---|
| `OptionRecord.description_text` | +0x0 (2 bytes) | verified | layout read from the row builder; file matched by shape and labels |
| `OptionRecord.label_text` | +0x2 (2 bytes) | verified | layout read from the row builder |
| `OptionRecord.type` | +0x4 (1 bytes) | verified | layout read from the row builder |
| `OptionRecord.default_value` | +0x5 (1 bytes) | verified | layout read |
| `OptionRecord.group` | +0x12 (1 bytes) | verified | layout read |
| `OptionRecord.category` | +0x13 (1 bytes) | verified | row builder |
| `OptionRecord.order` | +0x15 (1 bytes) | verified | row builder |
| `Save.key_table` | +0x13d3ab0 (8 bytes) | verified | read in the options code |
| `Save.language` | +0x13d40b0 (4 bytes) | verified | save field table via serializer 0x5d6360 |
| `Save.message_speed` | +0x13d40b4 (1 bytes) | verified | save field table |
| `Save.spectator_mode_row` | +0x13d40d0 (4 bytes) | verified | settings reader |

### Hook sites: Settings

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x2451e0 | 0xb001a428 |  | likely | called by the options parent frame in states 2/3 when +0x387 is set, followed by 0x24542c([0x35619c8]): the save trigger (likely) (caller 0x1012b1c) |
| main+0x24542c | 0xf9400c08 |  | likely | takes [0x35619c8]; part of the options-close save trigger (likely) (call after 0x2451e0) |
| main+0xe81e94 | 0x7100091f | `Settings::OptionGetSet` +0x358 | verified | compare of the loaded participant count with 2 (cursor read: value - 2 if < 3) (cmp w8,#2 after the subtraction at 0xe81e90) |
| main+0xe824ac | 0x7100091f | `Settings::OptionGetSet` +0x970 | verified | compare of the cursor with 2 before writing cursor+2 back (upper bound of 3 choices) (cmp w8,#2; add w8,w8,#2 at 0xe824c0) |
| main+0xe82664 | 0x382a6928 | `Settings::OptionGetSet` +0xb28 | verified | byte store of the chosen participant count into R+0x13d40d4 (strb after the offset is built at 0xe824b8/0xe8265c) |
| main+0xe82840 | 0xd503237f |  | verified | Run/Jump swap (option 4): rewrites the key entries of rows 2 and 0xc of the button assignment table (read in the code) |
| main+0x1006470 | 0xd503237f |  | verified | confirm dialog state 0xc; 0x100b3c0 builds the dialog text (likely) (read statically) |
| main+0x100b294 | 0x3950a668 | `Settings::OptionsDrawRow` +0x394 | verified | instruction after the row widget call in OptionsDrawRow: x19 = row, id at row +0x420; label text is set with 0xf35f20(row, 4, 0xa8, s) (read statically) |
| main+0x1013e4c | 0xd503237f |  | verified | tab input of the in-play options parent (class 0x62) (read statically) |


### Functions: Save data

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Stage::StageReady` | main+0xb56e0 | verified | listing: calls the autosave nudge 0x4577e4 with (1, 0) |
| `Stage::GetSavePermissionBit` | main+0xbba74 | verified | 0xbba74 call at the end of 0x5ae060 |
| `Story::StepActionAutosaveNudge` | main+0x10be20 | verified | read in the static code reading code |
| `Save::CountAdvanceRecordsBit0` | main+0x1146c0 | guess | loop read; record meaning a guess |
| `Save::AdvanceRecordBit1` | main+0x114714 | likely | read; meaning a guess |
| `Save::GetRootFlagA0` | main+0x114750 | likely | read |
| `Event::IsGlobalEventBusy` | main+0x1176a4 | verified | 0x1176a4..0x1176cc |
| `Session::PlayerNameByUserId` | main+0x3ba780 | verified | static code reading; same walk in 0x581da0 (bool) and 0x5bfce0 (byte +0x30) |
| `Save::RequestAutosaveNow` | main+0x4577e4 | verified | disassembly |
| `Event::WriteFestRecordTableA` | main+0x4f0da0 | verified | read in the static code reading code |
| `Event::WriteFestRecordTableB` | main+0x4f0f80 | verified | read in the static code reading code |
| `Save::CreateDirectoryObject` | main+0x5a6f20 | verified | constructed from the save manager ctor; slot sizes read from the allocation sizes |
| `Save::RawFieldHook` | main+0x5a71e0 | verified | read both stream modes in the listing; unmatched hash leaves the field default |
| `Save::TagFileName` | main+0x5a75c8 | likely | referenced by the tag-file branch |
| `Save::LoadFieldDirectoryTagData` | main+0x5a7940 | likely | called by 0x5ab1a8 at the no-directory branch; result copied into the directory object |
| `Save::SaveJobEntry` | main+0x5a7bb0 | verified | job chain |
| `Save::BuildSaveJob` | main+0x5a7c20 | verified | read in the static code reading code at 0x5a7edc..0x5a7fb0 |
| `Save::BuildLoadJob` | main+0x5a8748 | verified | read in the static code reading code; callers 0x241cf4, 0x241e18, 0x2458c4 |
| `Save::BackupGameSaveJob` | main+0x5a8a34 | verified | callers include menu saves and autosave state 2 |
| `Save::DeflateBuffer` | main+0x5a9480 | verified | called from 0x5aa3e0 before the length store |
| `Save::WriteSaveFileHeader` | main+0x5a9600 | verified | listing 0x5a96d4..0x5a9704 |
| `Save::WriteSaveHeaderAlt` | main+0x5a9d00 | verified | csel of the three sizes at 0x5a9d24..0x5a9d40 |
| `Save::WriteSaveRequest` | main+0x5aa0e0 | verified | listing; passes w5 = w3 & 1 at 0x5aa1d8 / 0x5aa24c; only caller 0x5a7c20 (call at 0x5a7fd8) |
| `Save::BuildSaveFile` | main+0x5aa3e0 | verified | listing: compression call then stores of the end offset and request fields |
| `Save::PreSaveFixups` | main+0x5aa8b8 | verified | listing |
| `Save::LoadSaveJob` | main+0x5aac60 | verified | listing of the load path; error codes stored in the job result |
| `Save::PickFieldDirectory` | main+0x5aaf40 | verified | table dump and the lookup code; ids match the directory files by size |
| `Save::CopyFieldDirectory` | main+0x5ab1a8 | verified | listing; the copy fills the slot that the raw-field hook later reads |
| `Save::ReadSaveFile` | main+0x5ab420 | verified | listing: range compare and the block copy into the save root |
| `Save::AutosaveMachine` | main+0x5adbb0 | verified | jump table 0x280a8ae -> 0x5adc40 / 0x5adc84 / 0x5adcc0 / 0x5add34 / 0x5adde0 / 0x5ade04 |
| `Save::AutosaveReadiness` | main+0x5ae060 | verified | every gate listed in the notes; also used by native save UI callers |
| `Save::AutosaveSnapshot` | main+0x5ae428 | verified | 0x5ae428..0x5ae788; copies the holder at 0x5ae554..0x5ae568 |
| `Save::ChooseAutosaveKind` | main+0x5ae78c | verified | read in the save-kind analysis |
| `Save::SaveRootCtor` | main+0x5aec04 | verified | listing |
| `Save::SaveMemberRecordsB` | main+0x5aed70 | verified | fixed 4 bound |
| `Save::ResetSaveRoot` | main+0x5aee00 | verified | called from the title boot machine; callees read in the listing |
| `Save::SaveDataDefaults` | main+0x5aef60 | verified | listing 0x5af078..0x5af08c shows the nickname copy and the UUID generator call |
| `Save::ResetHeaderBlock` | main+0x5af240 | likely | listing |
| `Save::HolderSerialize` | main+0x5b36c0 | verified | vcall at 0x5a98d4 reaches it; also writes the bags |
| `Save::BagHolderSerializer` | main+0x5b3700 | verified | read; mode 2 (autosave) is handed the snapshot copy |
| `Save::SerializeStoreItemInventory` | main+0x5b3dc0 | verified | serializer read in a static code reading |
| `Save::InitSaveDefaults` | main+0x5b5dc0 | verified | read in the code; listed as bulk writer of the history |
| `Save::SerializeSaveData` | main+0x5b8080 | verified | chain read from SaveData down to the Cloud block |
| `Save::MakeCarryOverSnapshot` | main+0x5b8e64 | verified | called on the leave path instead of a save request |
| `Save::RestoreCarryOverSnapshot` | main+0x5b9db0 | verified | called by 0xb3378 before the arrival placer |
| `Save::CtorSaveCommon` | main+0x5c6400 | likely | scan |
| `Save::SerializeCommonSave` | main+0x5ca320 | verified | static code reading body @0x5ceaa4..0x5cec60; old save versions copy the single old name into the current language slot first |
| `Save::SerializeStageSave` | main+0x5d2c40 | verified | pseudocode and listing 0x5d4038..0x5d4150 |
| `Quest::SerializeStoryBlock` | main+0x5d7520 | verified | field names in its serializer strings |
| `Home::SerializeHomeRecord` | main+0x5e96cc | likely | static code reading interleaves branches; three offsets confirmed by use |
| `Save::AIStateSerializer` | main+0x5eba00 | verified | save field table |
| `Save::CharacterComponentArrays` | main+0x5edb60 | verified | component read |
| `Save::ConvertLegacyCloudCommon` | main+0x5f0820 | likely | named as an unconditional user of the Cloud range |
| `Save::SerializeOwnCommonContainer` | main+0x5f11a0 | verified | offset comparison |
| `Save::SaveStageAIStateComponent` | main+0x5f4240 | verified | component read |
| `Save::FindSpecialtyOverrideA` | main+0x5fa154 | likely | named in the notes with its sibling 0x5fa19c |
| `Save::FindSpecialtyOverrideB` | main+0x5fa19c | likely | named in the notes with its sibling 0x5fa154 |
| `Save::SerializeBuildRecord` | main+0x5fd068 | verified | field-name list of the serializer |
| `Save::SerializeBuildingMoveRecord` | main+0x5fe848 | verified | field-name list of the serializer |
| `Save::SerializeCloudStageSaveData` | main+0x60ca60 | verified | whole function read |
| `Save::EventCampaignSerializer` | main+0x60fa00 | verified | field table |
| `Save::WriteSaveName` | main+0x66c020 | verified | listing |
| `Save::ConstructCloudStageObject` | main+0x66f4a0 | verified | ctor chain read |
| `Save::ConstructCloudCommonContainer` | main+0x6716c0 | verified | both listings compared |
| `Save::CopyBagsToSnapshot` | main+0x6794c0 | verified | read |
| `Save::ConstructOwnCommonContainer` | main+0x679ae0 | verified | listing compared with 0x6716c0 |
| `Tables::LookupRecordFlag` | main+0x71e050 | verified | 0x71e050..0x71e0a4 |
| `Save::SaveRequestMenuCtor` | main+0xff9d3c | verified | class table |
| `Save::ShowSaveErrorApplet` | main+0x112b80c | likely | callers pass the save task error |
| `Save::SaveStreamTell` | main+0x113af58 | verified | listing |
| `Save::SaveStreamSeek` | main+0x113af68 | verified | listing |
| `Save::SaveStreamCopy` | main+0x113af80 | verified | listing |

### Globals: Save data

| Name | At | Sure | Evidence |
|---|---|---|---|
| `SaveVersionTable` | main+0x28024d0 | verified | values read from the table, header u32 +4 matches |
| `SaveDirectorySlotByKind` | main+0x28029a0 | verified | table read at the directory slot selection |
| `SaveKindTable` | main+0x2803a80 | verified | read in the header writer |
| `SaveDirectoryCapacities` | main+0x2804230 | verified | table read when the directory object is built |
| `SaveDirectoryResourceTable` | main+0x280ba50 | verified | table dump read by 0x5aaf40 |
| `SaveObjectList` | main+0x280bab0 | verified | writer loop at 0x5a99a0..0x5a99e4 |
| `SavePathTypeNames` | main+0x3252eb8 | verified | table dump; used when building the name path |
| `OwnCommonContainerVtable` | main+0x3253770 | verified | ctor and serializer chain |
| `CloudCommonContainerVtable` | main+0x3253d40 | verified | ctor and serializer chain |
| `SaveRequestMenuVtable` | main+0x333bb90 | verified | class table |
| `SaveRootGot` | main+0x3483b60 | verified | used in several notes |
| `WorldDirtyByte` | main+0x3558bc4 | verified | readers 0x148630, 0x14a294, 0x172e60, 0x179980, 0x1e02e0, 0x1e0a40, 0x203020, 0x203210; cleared at 0x5a8c4c and by the serializer; set again about 6 ms after each autosave write |
| `SaveMgr` | main+0x35619d0 | verified | used for the directory object and the task error getter |
| `SlotEventModePtr` | main+0x35650e8 | verified | loop in 0x5ae060 fails on a zero mode word |
| `SlotEventQueuePtr` | main+0x3565100 | verified | checked in the readiness function 0x5ae060 |
| `SaveDirectoryObjectPtr` | main+0x3565150 | verified | named in the directory object description |
| `SaveFileSystemPtr` | main+0x36cadf0 | verified | checked together with MGR in the readiness function 0x5ae060 |

### Fields: Save data

| Name | At | Sure | Evidence |
|---|---|---|---|
| `AutoSave.timer` | +0x2054 (4 bytes) | verified | request and tick code |
| `AutoSave.enable_flags` | +0x2058 (1 bytes) | verified | checked by request and tick |
| `GameMgr.save_request` | +0x78 (16 bytes) | verified | 0xbcde0 writes; 0x240460 state 6 passes it to 0x241324 |
| `GameMgr.autosave_state` | +0x3bb5e0 (4 bytes) | verified | read in the area-move sequence state 6 |
| `GameMgr.autosave_timer` | +0x3bb5e4 (4 bytes) | verified | 0x43d3e0 stores; GM frame |
| `Player.look_slot_record_index` | +0x18b0 (8 bytes) | likely | 0x5ae248..0x5ae2f4 |
| `Player.state_byte_1ec2` | +0x1ec2 (1 bytes) | verified | 0x5ae2bc |
| `Player.flags_245e` | +0x245e (1 bytes) | verified | 0x5ae248..0x5ae2f4 |
| `Save.header_block` | +0x18 (240 bytes) | verified | copy at 0x5ab47c..0x5ab498 |
| `Save.header_id` | +0x1c (4 bytes) | likely | copied on write and load, not compared |
| `Save.save_flags` | +0xa0 (1 bytes) | verified | step action 9 and header pseudo rows |
| `Save.home_stage` | +0xa4 (1 bytes) | verified | read by the load sequence and 0xbd45c |
| `Save.advance_save_data` | +0x4a26a0 (1 bytes) | verified | save tree |
| `Save.event_campaign_save_data` | +0x6cec30 (8 bytes) | verified | serializer table and 0x60fa00 |
| `Save.event_campaign_history` | +0x6cec38 (90 bytes) | verified | serializer 0x60fa00 copies 0x5a bytes; readers 0x29dc70 |
| `Save.general_event_campaign_history` | +0x6cecb8 (424 bytes) | likely | serializer 0x60fac0..0x60fb38 |
| `Save.take_out_arrival_flags` | +0x6cfddc (1 bytes) | verified | readers 0xeff488, 0xeff21c, 0xeffac4, 0xf00a7c, 0xf2568c, 0xf256b0; writers 0xe88e3c, 0x492258 |
| `Save.rocket_house_drop` | +0x73b258 (8 bytes) | verified | serializer table and deposit work |
| `Save.rocket_house_electric_energy` | +0x73b260 (4 bytes) | verified | listing 0x7e70bc, 0x78d320 |
| `Save.rocket_house_phase` | +0x73b264 (2 bytes) | verified | close 0x7e67c0 writes with strh; 0x7e6a50..0x7e6a88 |
| `Save.known_user_names` | +0x73b428 (5200 bytes) | verified | 0x3ba780, 0x581da0, 0x5bfce0 |
| `Save.player_name_table` | +0x741799 (225 bytes) | verified | title keyboard stores and the serializer's language conversion |
| `Save.player_name_live` | +0x74187c (288 bytes) | verified | 0x5ca320 rebuild; writers 0x43d3e0 and 0xf6fc40; zeroed by 0x5c6400 |
| `Save.addon_history_flags` | +0x74199c (16 bytes) | likely | writer 0xb12a0 load step |
| `Save.specialty_override_slots` | +0x972d04 (40 bytes) | verified | finders 0x5fa154 / 0x5fa19c |
| `Save.bag_stored_table_cloud` | +0xfd85a0 (8 bytes) | verified | stage test in 0x575644 |
| `Save.access_flower_honey` | +0x13d32fe (68 bytes) | likely | serializer 0x5d2c40 and directory |
| `Save.elapsed_days` | +0x13d3638 (4 bytes) | verified | save field table via serializer 0x5d2c40 |
| `Save.month` | +0x13d3642 (1 bytes) | verified | save field table |
| `Save.day` | +0x13d3643 (1 bytes) | verified | save field table |
| `Save.stage_id` | +0x13d3a50 (1 bytes) | verified | Save serializer field table. |
| `Save.user_name` | +0x13d3a68 (33 bytes) | verified | copy at 0x5af078..0x5af088 |
| `Save.user_id` | +0x13d3a89 (16 bytes) | verified | 28 functions form this address; generated at 0x5af08c and overwritten by a load |
| `Save.player_count_setting` | +0x13d40d4 (1 bytes) | verified | read by host flows 0xe7d508; written by the Settings row |
| `Save.restore_today_flag` | +0x13d40d5 (1 bytes) | likely | checked at menu state 0x30 and in 0xe81668 |

### Hook sites: Save data

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0xb58cc | 0x9423a191 |  | likely | Cloud host save-soon test; 0x240cd8 is the Cloud host ignoring a failed save (hand pass chunk C1) |
| main+0xb8400 | 0xd503237f |  | verified | stage-update arm: ticks the trip record, picks camera work, tail-calls the autosave tick 0x5adbb0(AS, dt) at 0xb8da0 (arm of the stage update dispatch) |
| main+0xbd12c | 0x29102938 |  | verified | ordinary non-Cloud offline trip, kind 0, with save permission set: save kind 0 (0xbd0e0..0xbd12c; 0xbd1dc..0xbd1e8) |
| main+0x2146d8 | 0xd503237f |  | verified | attaches the world copy used by the save snapshot (success required in 0x5ae428) |
| main+0x2402a0 | 0x12003c29 |  | verified | 0x164-byte function, 7 callers (0xbcbb0, 0xc6fd4, 0xcb180, 0xd17b0, 0xd59a0, 0x23f000, 0x240460), calls 0x45d5a0 (call graph) |
| main+0x240674 | 0x7100151f |  | verified | departure sequence: kind -1 skips its save step here (0x240670..0x240680) |
| main+0x240d90 | 0x94000165 |  | verified | mode-4 departure posts save mode 0 once the task and AS are idle (for GM+0x80 < 5) (0x240d58..0x240d90) |
| main+0x241324 | 0xd503237f |  | verified | (MGR, save request, mode 0, 0): posts the save job; can refuse (returns 0) when the worker is busy or the per-stage record lookup fails; area-move code ignores the result (read in the static code reading code; refusal tests at 0x2413f4..0x241400) |
| main+0x2414b0 | 0xf9405c08 |  | verified | returns [*(main+0x35619d0)+0xb8]+0x608, the current save task's error number (short getter; setters are slot 18 of the save task vtables) |
| main+0x242fcc | 0x97fff8d6 | main+0x241f00 +0x10cc | verified | loader writes a shared island save request with the online byte = 1 (branch: stage 0x11 and GM+0x24 == 0, 0x242530..0x242540) (listing) |
| main+0x245200 | 0xd503237f |  | verified | writes the SYDAT (system / options) file; 7 callers (options screens, save-manager steps) (posts its own job; callers listed from the options code) |
| main+0x245cb0 | 0x3901ad0a | main+0x245740 +0x570 | verified | stores the did-not-disconnect flag into trip request +0x6b (byte store) |
| main+0x245fe0 | 0xd503237f |  | verified | save-manager sequence step; new-game save requests (cases 7 / 0x11); shows the save task's application error (sequence vtable 0x322ef48; error number from 0x2414b0) |
| main+0x247f00 | 0xd503237f |  | verified | backup notes text entry: header text id 8, buffer 0x101, max 0x20/0x40; stores Save+0x13d41dc and Save+0x13d40d7 (0x101 B each), language at Save+0x13d42e0 / +0x13d41d8; returns 1 (static code reading read) |
| main+0x2aa774 | 0xd503237f |  | verified | uses the local player's own name/UUID from the system save instead of the member table for the local slot (with 0x2c8e04) (read in the listing) |
| main+0x2fc0bc | 0xf0018c29 |  | verified | copies the own user id (16 bytes at R+0x13d3a89) (disassembly) |
| main+0x5a733c | 0x94040e81 | `Save::RawFieldHook` +0x15c | likely | inside the raw-field hook: the field path string buffer (sp+0x11f) is complete here (path appended just before the hash call) |
| main+0x5a96e4 | 0x394322e8 | `Save::WriteSaveFileHeader` +0xe4 | verified | header+0xc8 = (header+0xc8 & ~2) \| (w5 & 1 ? 2 : 0): stores the request's online byte as the did-not-disconnect bit (listing 0x5a96e4..0x5a9704) |
| main+0x5a98d4 | 0xd63f0100 | `Save::WriteSaveFileHeader` +0x2d4 | verified | virtual call dispatching the holder component serializer 0x5b36c0 -> 0x5b3700 (object list contains component 3, the holder) |
| main+0x5a9998 | 0xf8410d15 | `Save::WriteSaveFileHeader` +0x398 | verified | CMNDAT snapshot dispatch loads the holder S and passes it as x0 to the holder serializer (ldr of S before the vcall) |
| main+0x5a9a78 | 0xd100c3a0 | `Save::WriteSaveFileHeader` +0x478 | verified | end of the outgoing CMNDAT write before stream cursor teardown (outgoing bytes are final here) (reached on every mode-0 and mode-2 CMNDAT write) |
| main+0x5ab3f0 | 0x97fff154 | `Save::CopyFieldDirectory` +0x248 | verified | call to 0x5a7940 for a save version with no romfs directory (bl at this address) |
| main+0x5adc74 | 0x940000fb | `Save::AutosaveMachine` +0xc4 | verified | step 0 call of the readiness function 0x5ae060 (timer expiry path) |
| main+0x5adc78 | 0x36001dc0 | `Save::AutosaveMachine` +0xc8 | verified | exit when readiness bit 0 is clear: step and request bit stay as they were (branch after the call) |
| main+0x5adc84 | 0x940000f7 | `Save::AutosaveMachine` +0xd4 | verified | step 1 re-checks readiness 0x5ae060 (second veto point) (call in step 1 code) |
| main+0x5adc98 | 0x34000ce8 | `Save::AutosaveMachine` +0xe8 | verified | step 1 requires the byte at main+0x3558bc4 to be nonzero, else the world copy is cancelled and the step jumps to 5 (cbz after the byte load) |
| main+0x5adf78 | 0x9400012c | `Save::AutosaveMachine` +0x3c8 | verified | step 1 calls the snapshot builder 0x5ae428 (call in step 1 code) |
| main+0x5ae02c | 0xb9205274 | `Save::AutosaveMachine` +0x47c | verified | stores step 1 when readiness passed (store of the step word) |
| main+0x5ae0c0 | 0x2a0003f3 | `Save::AutosaveReadiness` +0x60 | verified | copies the local slot count (1 or 2) from 0x1149c to w19 for every per-slot loop below (mov w19,w0) |
| main+0x5ae110 | 0x3400090e | `Save::AutosaveReadiness` +0xb0 | verified | fails the save when the slot's u32 mode word at MS+0x140+4*i is zero (cbz in the slot loop) |
| main+0x5ae1c4 | 0x54000360 | `Save::AutosaveReadiness` +0x164 | verified | fails the save when the slot mode is 4 or 12 (b.eq after the compares) |
| main+0x5ae1d0 | 0x54fff9a1 | `Save::AutosaveReadiness` +0x170 | verified | loop branch of the mode+queue slot loop (b.ne back edge) |
| main+0x5ae224 | 0x54fffee1 | `Save::AutosaveReadiness` +0x1c4 | verified | loop branch of the mode-only slot loop (queue absent) (back edge) |
| main+0x5ae294 | 0x54000320 | `Save::AutosaveReadiness` +0x234 | verified | loop branch of the per-actor readiness loop (slot 0 = PM+0x30, slot 1 = PM+0x38) (back edge) |
| main+0x5ae2bc | 0x54fffba0 | `Save::AutosaveReadiness` +0x25c | verified | rejects a present actor whose u8 +0x1ec2 equals 13 (b.eq in the per-actor loop) |
| main+0x5ae35c | 0x3607f6a0 | `Save::AutosaveReadiness` +0x2fc | verified | rejects when GM+0x8f bit 6 (mask bit 30) is clear (tbz in the stage/permissions block) |
| main+0x5ae3a0 | 0x54fff440 | `Save::AutosaveReadiness` +0x340 | verified | loop branch of the queue-only slot loop (event mode object absent) (back edge) |
| main+0x5ae56c | 0x52981008 | `Save::AutosaveSnapshot` +0x144 | verified | after the bag copy: x21 is the holder base S; AS+0x10 = S (stored at 0x5ae560); the online-bag base is S+0x10 inside the holder (holder ctor 0x5b05e0 installs the vptr at S; same S reaches 0x5b3700 via 0x5a9998) |
| main+0x5af08c | 0x94865d09 | `Save::SaveDataDefaults` +0x12c | verified | call of the UUID generator that makes the new user id (call target is the platform UUID generator) |
| main+0x5af744 | 0xf10012df | `Bag::PreSaveCopyMemberBags` +0xa4 | verified | loop bound 4 of the member-record save walk (cmp x22,#4) |
| main+0x5b5f20 | 0x52808008 | `Save::InitSaveDefaults` +0x160 | verified | loop writing state 1 into 1024 story-quest state bytes from Save+0x4a3700 (S+0x1060), stride 2 (capstone 0x5b5e84..0x5b5f60) |
| main+0x5b5f40 | 0x91200348 | `Save::InitSaveDefaults` +0x180 | verified | loop writing state 1 into 256 DLC quest state bytes from Save+0x4a3f00 (S+0x1860) (capstone) |
| main+0x66c02c | 0xd503237f | `Save::WriteSaveName` +0xc | verified | the pacibsp inside WriteSaveName (a shrink-wrapped prologue; not a function entry) (listing) |
| main+0xe7c064 | 0x97d76de0 | main+0xe7c00c +0x58 | verified | session-manager state 0x19 calls the ordinary autosave request here (before state 0x1a calls 0xbf054) |
| main+0xfb9428 | 0x97d278ef | main+0xfb9270 +0x1b8 | verified | Save and Quit Yes: calls 0x4577e4(AS, 1, 0) (autosave now) then screen state 3 waits for AS steps 1 and 2 (pause UI update (+0x1b8) called from 0xfb91ec; state 2 polls the Yes/No dialog at 0xfb93f4, recheck of action 0xe at 0xfb9404) |
| main+0xfb9490 | 0xb9007909 | main+0xfb9270 +0x220 | verified | quit trip: state 5 waits MGR idle and AS idle, writes GM+0x78 = {type 2, stage 0, home 0, online 0, kind -1}, queues trip 4 (0x240460 enters its save state 6 only for unsigned kind < 5, so kind -1 posts no save and goes to the title) |
| main+0xfc6e30 | 0x97d5ac20 |  | verified | visitor pause menu sets 64/109 (return to the home area); no Save and Quit for a visitor (static trace) |
| main+0xfd2858 | 0x97d213e3 |  | verified | config/DLC screen 0x16d asks for an autosave after the readiness check (also 0xfd2f10) (0xfd2834..0xfd2858) |
| main+0xffa900 | 0x97c91a89 |  | verified | common-file direct write post that bypasses any GameShare veto (enters 0x241324 directly) |


### Functions: Stages and areas, travel

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Stage::IsStageChangeRequested` | main+0x92210 | likely | read in the tick gates |
| `Stage::BuildStageEntryMask` | main+0xb0d74 | verified | called by 0x241968 right after the copy; the clear is conditional on the offline byte |
| `Stage::StageEntryLoaderState4` | main+0xb12a0 | verified | pseudocode read; target of the owner-id memcpy at 0xb1530 not resolved |
| `Stage::WriteDefaultSavedSpot` | main+0xb2560 | verified | stores read in the listing |
| `Stage::LoaderStateC` | main+0xb2874 | verified | read in the static code reading code |
| `Stage::StageStart` | main+0xb2920 | verified | read in the static code reading code; runs when loader state is 0xd |
| `Stage::ArmContentsFromSave` | main+0xb2d20 | verified | read in the static code reading code; reads only static data and saved record ids |
| `Story::StartStoryLines` | main+0xb2f00 | verified | read in the code |
| `Stage::CarryOverRestore` | main+0xb3378 | verified | read in the static code reading code |
| `Stage::PlaceOnArrival` | main+0xb3480 | verified | decision tree read branch by branch |
| `Stage::PlayStart` | main+0xb4240 | verified | single caller 0x241f00; no early return; call order 0xb4a14, 0xb4b60, 0x1353a0, 0xb50a0 then lock releases |
| `Stage::StageLeave` | main+0xb6150 | likely | call in sequence state 4 |
| `Stage::IsSpecialSessionBit` | main+0xb62e4 | verified | getter list of the mask readers |
| `Stage::BuildMaskType3` | main+0xb7eb0 | verified | static code reading and capstone |
| `Stage::BuildStage11Mask` | main+0xb7fa0 | verified | jump table 0x28058f0; stage table row 17 is type 3 |
| `Travel::InitTripRecord` | main+0xbca50 | verified | body read |
| `Travel::AreaMoveByIndex` | main+0xbda20 | verified | callers scan; callbacks tail-call so x30 cannot name them |
| `Travel::SetDeparturePending` | main+0xbdc60 | verified | callers and clears read |
| `Travel::ReceiveStageMove` | main+0xbe5f0 | verified | read in the static code reading code (corrected by a second pass) |
| `Stage::QueueEvent1091B` | main+0xd17b0 | verified | static code reading |
| `Stage::QueueEvent1091A` | main+0xd59a0 | verified | static code reading |
| `Story::StoryLineStepActions` | main+0x10afc0 | verified | read in the code; called from the line start 0x10aaa8 and the bus |
| `Story::StoryBusStep` | main+0x10b580 | verified | called from the bus GM+0xd0 each frame |
| `Story::StepActionStageFlag0` | main+0x10bdc8 | verified | read in the static code reading code |
| `Story::StepActionCounter` | main+0x10c248 | verified | read in the static code reading code |
| `Story::StepActionTownRegister` | main+0x10c270 | verified | read in the static code reading code; row 6 of the step table at slot 0x322d6b8 |
| `Story::StepActionStoryBit` | main+0x10c4b8 | verified | read in the static code reading code |
| `Story::StepActionStageFlag1` | main+0x10c4d8 | verified | read in the static code reading code |
| `Ability::IsCurrentTownUnlocked` | main+0x114524 | verified | byte table packed in constant 0x9759585756 |
| `Ability::IsTownUnlocked` | main+0x114574 | verified | read |
| `Stage::StageStartResidents` | main+0x11915c | verified | calls 0x4a380 three times, returns 0x119250 / 0x1192b0 / 0x119310 |
| `Event::QueueMoveEvent107b` | main+0x467400 | likely | scan of ldr xN,[x,#cb*8] after GOT 0x3484e08 |
| `Event::EventCallback52` | main+0x49ba2c | verified | disasm 0x49ba2c..0x49bb54 |
| `Event::EventCallback53` | main+0x49badc | verified | disasm |
| `Tables::ScanCloudFriendHomeRecords` | main+0x4c2900 | verified | disasm 0x4c2a20..0x4c2a4c |
| `Travel::SurveyCommandHandler` | main+0x55aaa4 | verified | read in the static code reading code |
| `Travel::PollEnd` | main+0x5820bc | verified | member end is the survey-command handler 0x55aaa4 tail-calling it |
| `Travel::PollAllAtStep` | main+0x582900 | verified | read in the static code reading code |
| `Travel::PollBuildEnd` | main+0x582cc0 | verified | read in the static code reading code |
| `Stage::ResetStageEntry` | main+0x5af380 | verified | pseudocode of 0xb12a0 and 0x5af380 plus listing 0x5af470..0x5af530 |
| `Stage::PostStageLoadFixup` | main+0x5af540 | verified | pseudocode of 0x5af540 and 0x608060 |
| `Stage::VisitorStageLoadStep` | main+0x5b0100 | verified | read |
| `Stage::StageHostCheckHelper` | main+0x5bb8e0 | verified | call graph |
| `Stage::GetSpawnPoint` | main+0x6ffb90 | likely | callers of this entry are only the two branches of 0xb3480 |
| `Stage::IsCloudIslandStage` | main+0x77ecb0 | verified | whole body read as a listing; caller scan by bl; every result in the 36 talk functions read had exactly one tbz/tbnz reader |
| `Travel::GateTriggerUpdate` | main+0x7b0420 | verified | read in the static code reading code and runtime trace; first word pacibsp |
| `Travel::AreaGatePartyCase` | main+0x7b0c50 | verified | disassembly 0x7b07dc..0x7b07f8 and 0x7b0cf8 |
| `Travel::GateEntry` | main+0x7b0d80 | verified | called from 0x7b0690 at 0x7b0aac |
| `Travel::AreaGateOpenTest` | main+0x7b0f20 | likely | seen in a trace |
| `Stage::GatePassageExit` | main+0x7cbc88 | verified | disasm; TRAVEL-RE |
| `Travel::TabletDestinationHandler` | main+0x7cc180 | verified | 0x7cc450..0x7cc53c, 0x7cc874..0x7cc90c |
| `Stage::ResetGatePassageExit` | main+0x7cd0b8 | verified | disasm |
| `Stage::IsCurrentStageTown` | main+0x80e790 | verified | hand pass of the 14 sites: all read GM+0x18 |
| `Stage::IsStageType4` | main+0x8d0ce0 | likely | predicate list in the census brief |
| `Stage::IsTownOrCloudStage` | main+0x980c80 | likely | predicate list in the census brief; only one caller site examined |
| `Stage::IsStoryStageType` | main+0x98c7f0 | likely | predicate list from the census brief and scan of its callers |
| `Travel::IslandRequestMachine` | main+0x99cac0 | verified | whole-function reads (supersedes the older 0x99cd14 row) |
| `Stage::IsCloudIslandStage_99df10` | main+0x99df10 | verified | body is compare with 0x11 and set |
| `Stage::IsTownStageType` | main+0x9b97f0 | verified | census pass over all bl sites; 66 sites read and the answer is overwritten by IsVisitor before use |
| `Stage::GetStageDefaultSpot` | main+0x9b98a0 | likely | called by 0xb2560 |
| `Stage::GetStageDefaultFacing` | main+0x9b99c0 | likely | called by 0xb2560 |
| `Stage::IsDreamStageType` | main+0x9b9ac0 | likely | predicate list in the census brief; one site read |
| `Travel::VisitorJoinTrip` | main+0xe7cec0 | verified | read in the static code reading code |
| `Stage::SubmitStageTrip` | main+0x113b460 | verified | live runs; kind 4 before 2 hung the main thread for 10 s |

### Globals: Stages and areas, travel

| Name | At | Sure | Evidence |
|---|---|---|---|
| `TripKindByReasonTable` | main+0x2805a0d | verified | jump-table decode in 0xbd45c |
| `StageLoaderSequenceVtable` | main+0x322ee88 | verified | pointer-table row read; slot 2 is the enter step |
| `StageLimitsPtr` | main+0x3483b70 | likely | read in 0x45f2a0 |
| `TripSubmitObject` | main+0x3561890 | verified | 13 callers pass it |

### Fields: Stages and areas, travel

| Name | At | Sure | Evidence |
|---|---|---|---|
| `GameMgr.warp_point` | +0x1a (1 bytes) | likely | visitor trip sets 0xff; placer branch (2) tests < 0x20 |
| `GameMgr.load_flag` | +0x20 (4 bytes) | verified | copied from GM+0x50 by 0x241968 |
| `GameMgr.load_mode` | +0x24 (4 bytes) | verified | 0x241968 copy; loader 0x241b20 and fixup 0x5af540 branch on it |
| `GameMgr.notice_cloud_failed` | +0x3a (1 bytes) | verified | loader condition GM+0x3a\|GM+0x3b |
| `GameMgr.notice_not_disconnected` | +0x3b (1 bytes) | verified | 0x241968 copy; read by 0x241f00 |
| `GameMgr.entry_online` | +0x3c (1 bytes) | likely | 0x241968 then 0xb0d74 |
| `GameMgr.entry_host` | +0x3d (1 bytes) | likely | 0x241968 then 0xb0d74 |
| `GameMgr.entry_spectator` | +0x3f (1 bytes) | likely | 0x241968 then 0xb0d74 |
| `GameMgr.entry_special` | +0x40 (1 bytes) | likely | 0x241968 then 0xb0d74 |
| `GameMgr.trip_request` | +0x48 (16 bytes) | verified | 0xbcde0 and 0xe7cec0 stores; 0x241968 copy |
| `GameMgr.trip_own_stage` | +0x49 (1 bytes) | verified | as above |
| `GameMgr.stage_point_table` | +0xc0 (8 bytes) | verified | effect handlers |
| `GameMgr.stage_trip_record` | +0x3bb600 (32 bytes) | likely | callers read; size assumed to cover to +0x3bb61f |
| `Save.visited_stage_bits` | +0x98 (4 bytes) | likely | header pseudo row; condition leaf 0xb09 and the trip filer |
| `Save.saved_spot` | +0x13d3644 (4 bytes) | verified | read by the arrival placer, 0x28bcb4 and join area list; writers 0xb2560, 0x8700e0, 0x969320 |
| `Save.saved_spot_facing` | +0x13d3648 (1 bytes) | verified | read with the saved spot |
| `Save.warp_point_id` | +0x13d3a59 (1 bytes) | likely | store in the arrival placer branch (2) |

### Hook sites: Stages and areas, travel

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0xb0f74 | 0xaa0003f3 | `LinkPlay::BuildPermissionMask` +0x14 | verified | first instruction after the frame (word aa0003f3, mov x19,x0): x1 = online, x2 = host, x3 = spectator, x4 = special; x3 goes to w22 at 0xb0ff4, w4 tested at 0xb0f78 (capstone 0xb0f74..0xb0ffc) |
| main+0xb0f78 | 0x360003c4 | `LinkPlay::BuildPermissionMask` +0x18 | verified | special pattern (w4 set): only bits 26 and 35 (loop 0xb0f78..0xb0fec) (capstone) |
| main+0xb1030 | 0xf2c0002d | `LinkPlay::BuildPermissionMask` +0xd0 | verified | story area online: x13 = 0x87800000 then movk #1 lsl 32 (word f2c0002d): the movk replaces only bits 32..47 so bits 0..31 of x13 are kept; the loop at 0xb1064 sets bit i (<= 34) when x13 has it; bits 33/34 from the host flag (host -> GM+0x90 bit 1 else bit 2); bit 35 always cleared (capstone 0xb1008..0xb10c8; w3 (spectator) not read in this block) |
| main+0xb10d0 | 0x942421c8 | `LinkPlay::BuildPermissionMask` +0x170 | verified | type-3 test choosing the town pattern (0xb7eb0) vs the Spectator pattern 0x187800000; Cloud tail through 0x99df10 is dead (hand read, MASK-RE agrees) |
| main+0xb1100 | 0xf2c0002c | `LinkPlay::BuildPermissionMask` +0x1a0 | verified | type 3 with w3 (Spectator) set: x12 = 0x87800000 and movk #1 lsl 32 (word f2c0002c) adds bit 32; same Spectator pattern as the story area (block 0xb10dc..0xb1190) (capstone) |
| main+0xb1194 | 0x5280002a | `LinkPlay::BuildPermissionMask` +0x234 | verified | offline story area: loop sets bit i unless 31 <= i <= 35, so the mask is 0x7fffffff (0xb1194..0xb11d4) (capstone) |
| main+0xb1228 | 0x2a1f03e8 | `LinkPlay::BuildPermissionMask` +0x2c8 | verified | other stages (type 0, temporary trip island type 2 = stage 0xb, type 4 = 0x12..0x1f): bits 0..30 set and 31..35 cleared even when online is set, so IsOnline/IsHost/IsVisitor read 0 there (0xb1228..0xb1274) (capstone) |
| main+0xb1278 | 0xa9424ff4 | `LinkPlay::BuildPermissionMask` +0x318 | verified | common epilogue of every non-tail path (word a9424ff4), x19 = GM (capstone) |
| main+0xb35a0 | 0xb9402668 | `Stage::PlaceOnArrival` +0x120 | verified | start of the visitor branch (5) of the arrival placer (0xb35b4 entry of the branch, 0xb3790 tail, 0xb37a8 line-up call) (branch reading) |
| main+0xb35b4 | 0x90019e88 | `Stage::PlaceOnArrival` +0x134 | verified | entry of the visitor branch (5): reads the saved spot R+0x13d3644 and places the local player (branch reading) |
| main+0xb37a8 | 0x52800020 | `Stage::PlaceOnArrival` +0x328 | likely | end of arrival placing, before the session line-up 0x28de14 runs (branch reading) |
| main+0xb3d08 | 0x942333de |  | likely | re-applies the town template R+0x13d32f8 in stages 0xc / 0x11 through setters 0x5c3ea4 / 0x5c4174 / 0x5c407c / 0x5c3f94 (Cloud / copy / own random island history) (hand pass; select that already works for visitors) |
| main+0xb69a8 | 0x940746b6 |  | verified | forced full transition can remove the guest actor here, even with GameShare active (0xb69a8) |
| main+0xb7f94 | 0xd65f03c0 | `Stage::BuildMaskType3` +0xe4 | verified | the only ret of the type-3 mask builder; x0 is still GM+0x8c and no instruction in 0xb7eb0 writes x0 (capstone 0xb7eb0..0xb7f94) |
| main+0x231224 | 0x52800228 |  | verified | submits stage trip kind 0 or 3 at boot (seen as the caller at boot) |
| main+0x2319b0 | 0x90019988 |  | verified | submits stage trip kind 2 about 8 s after the player is home, and kind 3 on arrival after a 4 (seen as the caller with kinds 2 and 3) |
| main+0x23f000 | 0xd503237f |  | verified | enter (slot 2) of sequence kind 4 (vtable 0x322ee08): runs once per area-move sequence; switches on GM+0x5c; 0 gives event 0xec0 or 0xeab; 1 -> 0xead; 2 -> 0xeb3 or 0x108a; 3..4 and >=5 fade only; sets ER+0x4022 (static code reading read; callback indices 0xec0 -> 0x8d (+0x468), 0xeab -> 0x96 (+0x4b0)) |
| main+0x240460 | 0xd503237f |  | verified | update of the area-move sequence (trip kind 4, vtable 0x322ee08): fade, stage leave 0xb6150, save in state 6, then stage loader (state table at 0x2809044 read) |
| main+0x240b04 | 0x97f9d607 |  | verified | departure sequence unloads the stage here (0x240af8..) |
| main+0x241968 | 0xd503237f |  | verified | loader slot 2: copies trip request GM+0x48.. into GM+0x18.. (GM+0x24 = trip +0x54), clears the request, runs 0xb0d74 (mask build) and 0x8d0ac0(stage) (listing: paired 16-byte copies then request clears; a visitor arrives with entry mode 2) |
| main+0x241b20 | 0xd503237f |  | verified | loader state 1: registers setup job 0x241e60, posts the CMNDAT/STGDAT read via 0x5a8748 if the save worker is idle (else no read) (read in the static code reading code) |
| main+0x241f00 | 0xd503237f |  | verified | stage loader update; state table at 0x2809062; state 0x26 starts the arrival event (0x1084 / 0x1085 after an online move, 0xeac first arrival) (read in the static code reading code) |
| main+0x242674 | 0x35003348 | main+0x241f00 +0x774 | verified | loader shows the did-not-disconnect (bank 2324 id 0x8b) or Cloud upload failed (0x1ab) notice when GM+0x3a\|GM+0x3b is set (branch and message calls to 0x242cdc..0x242d90) |
| main+0x244020 | 0xd503237f |  | verified | loader state 0x26 arm (stage != 0x11): reads Cloud Home R+0xadcdf8 and Cloud PartyMember R+0xc8d968 only through the three-way select (pseudocode read) |
| main+0x245cec | 0x52800168 |  | verified | submits stage trip kind 3 or 0 at boot (seen as the caller at boot) |
| main+0x49bad8 | 0x17f087d2 | `Event::EventCallback52` +0xac | verified | tail b 0xbda20 of callback cb 0x52 (word 0x17f087d2) (disasm; corrects an earlier note that placed it under cb 0x53) |
| main+0x49bb54 | 0x17f087b3 | `Event::EventCallback53` +0x78 | verified | tail b 0xbda20 of callback cb 0x53 (word 0x17f087b3) (disasm) |
| main+0x4a5b04 | 0x37000420 |  | verified | area-change veto while T is set (representative); another is 0x7cc878 (0x4a5b04) |
| main+0x7b06fc | 0x36000220 | `Travel::GateTriggerUpdate` +0x2dc | verified | instruction after bl 0x7659c8 in the gate press: tbz w0,#0 (word 0x36000220); bit 0 clear = a content record took the press (the gate never opens); gate handle in x19 (chain read) |
| main+0x7b09a0 | 0xb0016908 | main+0x7b0690 +0x310 | verified | gate case 0: walks the list 0x28ebb0() for a valid id that is not data id 0x2c and passes 0x257e44 / 0x286de4; found -> visitor: calls 0x2a1dc0(player, &id, 0, 0) for each (detaches them) then exits without entering; host -> 0x467980; none found -> 0x7b0d80 (the entry) (disassembly; IsVisitor call at 0x7b0a3c) |
| main+0x7b0a3c | 0x97e21b22 | main+0x7b0690 +0x3ac | verified | IsVisitor test (bl 0x376c4) in the gate's follower walk: a visitor detaches every follower of the list instead of entering (disassembly) |
| main+0x7b0aa4 | 0x97ebc4c7 | main+0x7b0690 +0x414 | verified | visitor branch call of 0x2a1dc0 (release / leave) for each follower in the gate's list (disassembly) |
| main+0x7b0b04 | 0x17ffff0f | main+0x7b0690 +0x474 | verified | return address after the 0x2e6ce0 scene queue at 0x7b0b00 for events 0xa7f / 0xa80 (the 'one companion' gate scenes) (disassembly) |
| main+0x7b0b18 | 0xd10073a1 | main+0x7b0690 +0x488 | verified | host branch of the gate's follower walk: calls 0x467980(player, &id, ..) (disassembly; body of 0x467980 not read) |
| main+0x7cbefc | 0x97e3c6c9 | `Stage::GatePassageExit` +0x274 | verified | bl 0xbda20 (area move by index) in the gate passage exit; word 0x97e3c6c9, return 0x7cbf00 (image search) |
| main+0x7cc878 | 0x360000a0 |  | verified | area-change veto while T is set (tablet destination handler) (0x7cc874..0x7cc928) |
| main+0xe7cf7c | 0x0a090017 | `Travel::VisitorJoinTrip` +0xbc | likely | computes the trip's spectator byte (+0x6f) from the found session's flag and the type-3 stage check (listing) |
| main+0xe7d028 | 0xf8054109 | `Travel::VisitorJoinTrip` +0x168 | verified | store of the visitor trip's entry mode (+0x54 = 2) (store seen in the listing) |
| main+0xe7d3d4 | 0xb9400269 |  | verified | submits stage trip kind 4 when hosting a shared island (seen as the caller of SubmitStageTrip with kind 4) |
| main+0xe7d4bc | 0xb9400269 |  | verified | submits stage trip kind 4 when joining a shared island (seen as the caller of SubmitStageTrip with kind 4) |


### Functions: The world: parts, placement, gimmicks

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Build::BuildLookupForState12` | main+0x3eb28 | guess | named in the state switch |
| `Player::IsLocalPlayerBusy` | main+0xb530c | likely | read via the update and the talk-bubble gate |
| `World::GameManagerFrame` | main+0xb80c0 | verified | static code reading |
| `World::UpdatePlayArea` | main+0xb9fe0 | verified | only caller 0xb8b18; also checks a stage-type 0xc rectangle (s16 at [[0x3483b70]+0x20]+0x72c..0x738), not studied |
| `Travel::FileStageMove` | main+0xbd5a0 | verified | all calls inside both machines read |
| `Gimmick::IsNormalPlayCellCheck` | main+0xbf8c8 | verified | listing |
| `Script::ScanGridForObject` | main+0x128b80 | verified | read |
| `Contents::ActBuildingState122a` | main+0x12e1d0 | verified | read in the code |
| `World::GetGridRecord` | main+0x14ebb8 | likely | read |
| `Build::SyncBuildState` | main+0x3f4344 | likely | called at the end of the advance |
| `World::LockAndFadePlayer` | main+0x4074e4 | verified | called from the handler on out |
| `World::ReleasePlayerLock` | main+0x407740 | verified | called in state 3 |
| `Travel::SetTravelVote` | main+0x417bcc | verified | static code reading code read; all callers listed |
| `Travel::GetPollStatus` | main+0x417c48 | verified | static code reading code read |
| `Gimmick::GetGimmickAtCellIfCat2or13` | main+0x480280 | verified | listings |
| `World::PullBackTeleport` | main+0x4e794c | verified | call verified static, spot verified runtime |
| `Gimmick::ApplyOwnershipChange` | main+0x538f60 | verified | listing 0x538f60..0x5390e8 |
| `LinkPlay::HostApplySyncOwnershipTail` | main+0x54cba4 | verified | listing 0x54cba4..0x54d0b8 |
| `Travel::TravelPollPhaseStep` | main+0x581af4 | verified | static code reading code read |
| `Travel::TravelPollTally` | main+0x5824a0 | verified | static code reading code read |
| `Travel::TravelPollResult` | main+0x582ae0 | verified | static code reading code read |
| `Player::PlaceObject` | main+0x594da0 | verified | read |
| `Building::SetMovingBuildingId` | main+0x5c3ac4 | verified | callers: building slots, 0x95fae0 (stage start resume), 0x969320 (Link Play handler) |
| `Building::GetMovingBuildingId` | main+0x5c3b64 | verified | read in the code; used by 0x78b2b0 |
| `Save::GetTreasureIslandFlag` | main+0x5c62e4 | verified | body read; field meaning from the save tree names |
| `Save::SetTreasureIslandFlag` | main+0x5c636c | verified | body read |
| `Save::ResetStageRecord` | main+0x5da2a8 | verified | whole body read; callers include the temporary trip island request tail |
| `Building::ReportBuildingFinished` | main+0x63f8a0 | likely | called by building vt+0x790 = 0x866924; that +0x790 being the finished step is likely |
| `Gimmick::GimmickSharedTick` | main+0x74b3d0 | verified | listing |
| `Gimmick::MultiUserLeaveCat2` | main+0x74cc60 | verified | listing 0x74cc60..0x74cd1c |
| `Gimmick::BindCompanionToPart` | main+0x74d5e0 | verified | listing |
| `Gimmick::IsObjectFree` | main+0x752340 | likely | called at 0x7b955c and 0x553144 |
| `Gimmick::GetGimmickOwner` | main+0x75256c | verified | listing |
| `World::FindPlacedObjectAtCell` | main+0x753200 | verified | used in the grant reply 0x539884, 0x539b00 |
| `Gimmick::MultiUserLeaveCat13` | main+0x7568f0 | verified | listing 0x7568f0..0x7569b8 |
| `Gimmick::SetSeatCreatureId` | main+0x7599d8 | verified | listing |
| `Gimmick::GimmickUseWrapper` | main+0x7659c8 | verified | listing; callers 0x74b484, 0x79602c, 0x7b06fc, 0x7b80d0, 0x7b9b0c, 0x7cc490, 0x7d5088, 0x7e469c, 0x7e8574, 0x7f6b48, 0x808d68, 0x82b8e4, 0x83d0b0, 0x85eae0 |
| `Gimmick::GetGimmickPart` | main+0x766780 | verified | static read |
| `Gimmick::GimmickLeaveBaseNoop` | main+0x7668b4 | verified | listing; vtable slot 0x228 scan |
| `Gimmick::BaseTakeOwnership` | main+0x767700 | verified | listing 0x767700..0x767928 |
| `Gimmick::BaseRelease` | main+0x76792c | verified | listing |
| `Gimmick::IsOwnedBySelf` | main+0x7685dc | verified | listing |
| `Gimmick::GimmickReleaseVt490` | main+0x768650 | verified | listings |
| `Gimmick::GetGimmickOwner_7689ac` | main+0x7689ac | verified | static read |
| `Gimmick::SetGimmickOwner` | main+0x768a60 | verified | static read |
| `Gimmick::IsGimmickSlotFree` | main+0x768f48 | verified | static read |
| `Gimmick::GimmickCanRelease` | main+0x769128 | verified | listing |
| `Gimmick::GimmickReleaseOneSlot` | main+0x769300 | verified | listing |
| `World::FirstOfOtherPlacedContainer` | main+0x7708cc | verified | correction of an earlier reading |
| `World::LookupPlacedObject` | main+0x7716c0 | verified | read in the static code reading code; build record first 6 bytes are exactly this key |
| `World::RegisterPlacedBlock` | main+0x7725c0 | verified | static code reading |
| `World::BlockTypeOf` | main+0x773c80 | verified | switch read |
| `World::FindBuildRecordByCell` | main+0x77706c | verified | walks the 16 records at Save+0xa316b0, stride 0x30 |
| `World::ReplacePlacedObject` | main+0x77d8e0 | verified | static code reading code read |
| `Gimmick::ApplyGrantReplyUse` | main+0x77e260 | likely | listing 0x539ab8..0x539b68 |
| `Gimmick::JoinWalkPlacedObjects` | main+0x77e360 | verified | listing |
| `Gimmick::LeaveWalkPlacedObjects` | main+0x77ece0 | verified | listing 0x77ece0..0x77ed94 |
| `World::ObjectIdToBuildingRow` | main+0x788340 | likely | fed by 0x8605cc with the object id; kit rows are told apart by the +0x32 key |
| `Building::IsMovingBuilding` | main+0x78b2b0 | verified | callers: placement validator 0x58b100, building slots +0x820 / 0x8782e4, 0x968900 |
| `Gimmick::ScriptStartGimmickByCategory` | main+0x78f4a0 | verified | listing 0x78f4a0..0x78f8dc |
| `Gimmick::TimedUseObjectTick` | main+0x7a5040 | verified | static code reading code read |
| `Gimmick::TimedUseObjectPress` | main+0x7a5e60 | verified | static code reading code and image read |
| `Gimmick::ChestClose` | main+0x7b8960 | verified | tbz at 0x7b8b68 after bl 0x313418; sends at 0x7b8dec, 0x7b8c5c |
| `Gimmick::Class32688e0Slot5` | main+0x7c0be0 | verified | listing 0x7c13d8..0x7c144c |
| `Gimmick::GimmickOwnerWrapperHostBit` | main+0x7c1450 | verified | checked in the listing |
| `Gimmick::Class32688e0Release` | main+0x7c1690 | verified | listing; calls |
| `Gimmick::Class32688e0Vt340` | main+0x7c2c84 | verified | listing 0x7c2c84..0x7c2dac |
| `Gimmick::PcObjectInteract` | main+0x7d4d80 | verified | disassembly and vtable table |
| `Gimmick::GimmickClassInteract` | main+0x7e73e0 | verified | static read of the branches |
| `Gimmick::GimmickClose82a460` | main+0x82a460 | verified | tbz at 0x82a558 |
| `World::PlacedObjectStateTick` | main+0x839d84 | verified | static code reading code read |
| `Gimmick::ReleaseStateMachine` | main+0x841c40 | verified | flow read |
| `World::InitBuildingObject` | main+0x858760 | verified | called from the three classes' slot-20 functions |
| `Build::ReadBuildStartTime` | main+0x858bc4 | likely | named as a reader of rec+0x18 |
| `Gimmick::BuildingUpdate` | main+0x859540 | verified | listing |
| `Build::BuildHasWorkerAtWork` | main+0x859b78 | verified | read |
| `Home::BuildingKitScreenOpen` | main+0x85b160 | verified | disassembly |
| `Home::BuildingKitStart` | main+0x85b430 | verified | REA listing and static code reading |
| `Gimmick::BuildingUpdateVisitor` | main+0x85cc48 | verified | listing |
| `Gimmick::GimmickClassRelease160` | main+0x85da94 | verified | listing |
| `Build::BuildKitPressHandler` | main+0x85e29c | likely | read; candidate for the countdown text unconfirmed |
| `Home::ReadBuildingProperties` | main+0x85fe9c | verified | property-name strings read in the function; stores into object and root +0xa316a8 records |
| `Home::WriteBuildingProperties` | main+0x8600dc | likely | mirror of the reader |
| `Build::GetTotalBuildTime` | main+0x8605f0 | verified | vtable slot; used by the advance rule |
| `Build::GetScaffoldStepCount` | main+0x861aa8 | verified | vtable slot; compared with the step in 0x86adb0 |
| `Build::ReadBuildingStream` | main+0x8637a0 | verified | read; one of the two writers of rec+0x28 |
| `Home::SetBuildState` | main+0x865da4 | verified | static code reading |
| `Home::BuildStateNoticeNonHost` | main+0x8665e4 | verified | static code reading |
| `Gimmick::BuildingFinished` | main+0x866924 | likely | listing; icall table is likely-grade |
| `Build::ShouldAdvanceAnyway` | main+0x86793c | likely | vtable slot |
| `Build::BuildLastStepHook` | main+0x869568 | likely | vtable slot; call order in the tick |
| `Build::BuildTickState7` | main+0x86adb0 | verified | read; gates listed in the notes |
| `Build::BuildTickState8` | main+0x86b3e0 | verified | vtable slot read |
| `Home::CheckBuildRequirements` | main+0x86bc20 | verified | disassembly |
| `Build::BuildStepAdvanceHookA` | main+0x86bd9c | likely | vtable slot |
| `Build::IsBuildWorkerAtWork` | main+0x86e704 | verified | read in full; the part's fields are written only where the actor's IsMine holds |
| `Gimmick::SetSavedSpotInFrontOfObject` | main+0x8700e0 | likely | stores in the listing; same slot in three gimmick vtables |
| `Build::BuildAfterStepEffects` | main+0x870444 | likely | vtable slot; reads rec+0x28 |
| `Build::BuildStepAdvanceHookB` | main+0x870e84 | likely | vtable slot |
| `Build::BuildUnderConstructionTick` | main+0x871314 | likely | vtable slot |
| `Home::ApplyBuildingState52` | main+0x8720ec | likely | read in the code; meaning of +0x52 likely only |
| `Home::BuildingStartScreenSide` | main+0x872160 | verified | disassembly |
| `Home::BuildingProgressDisplay` | main+0x873124 | verified | disassembly |
| `Build::BuildStepAdvanceHookA_Alt` | main+0x8761f8 | likely | vtable slot |
| `Gimmick::DowsingSearch` | main+0x94b9ec | verified | static code reading code read |
| `Gimmick::DowsingStageFiveSearch` | main+0x94be38 | verified | static code reading code read |
| `Gimmick::DowsingDigSpotSearch` | main+0x94c0e4 | verified | static code reading code read |
| `Gimmick::DowsingTick` | main+0x94d004 | verified | static code reading code read |
| `World::PlacedBuildingCellBox` | main+0x9512d8 | verified | arms and w0 readers read; w0 only read by tbnz at 0x951384 |
| `Home::ResumePendingBuildingMove` | main+0x95fae0 | likely | caller chain read statically |
| `World::SendRoomReplicationKind13` | main+0x968900 | likely | named as the sender of the reader above |
| `World::ReadRoomReplicationKind13` | main+0x969320 | verified | stores in the listing; called from 0x548e60 |
| `World::BuildDigSpotList2` | main+0x97dc20 | likely | earlier dig-spot study quoted |
| `Travel::SetIslandState` | main+0x99cd98 | guess | callee of 0x99cac0; body not read |
| `Travel::SendIslandMessage8` | main+0x99d030 | likely | call from 0x99cac0 read; sender body itself not read |
| `Travel::RequestPlainDreamIsland` | main+0x99d1a0 | verified | whole body read and compared with 0x99cac0 |
| `Travel::CanFileLeaveOffline` | main+0x99d4d4 | verified | whole body read |
| `Travel::CanFileGoOffline` | main+0x99df20 | verified | whole body read |
| `Travel::HostHandleIslandLeave` | main+0x9a0144 | likely | called from the leave machine state 0; callee list only |
| `Travel::HostHandleIslandOnline` | main+0x9a030c | guess | named in the census as an unread online helper |
| `Travel::HostHandleIslandType7` | main+0x9a0898 | likely | called from the leave machine state 7; callee list only |
| `World::BuildingObjectKind` | main+0x9d05d4 | likely | same vtable slot in the three classes |
| `World::BuildingObjectId` | main+0x9d06d0 | likely | identical slot target in the three building vtables |
| `Build::IsUnderConstruction` | main+0x9e4aec | likely | vtable slot; used in 0x859540 |
| `Build::GetStepDivisor` | main+0x9e4c6c | verified | vtable slot; used in the advance rule |
| `Travel::TravelPollPrompt` | main+0xa891f8 | verified | static code reading code read |
| `World::ShapeOverlapTest` | main+0x111c4c4 | verified | called from 0x7e820 |

### Globals: The world: parts, placement, gimmicks

| Name | At | Sure | Evidence |
|---|---|---|---|
| `TownStageMaskJumpTable` | main+0x28058cc | verified | jump-table decode |
| `Stage11MaskJumpTable` | main+0x28058f0 | verified | jump-table decode |
| `FacingTable` | main+0x2808b8c | likely | read by the visitor arrival placing |
| `BuildStateMessageVtable` | main+0x3256170 | verified | read in SetBuildState |
| `IslandMessage8Vtable` | main+0x3256d20 | verified | read in the themed request |
| `Category2ObjectVtable` | main+0x3262c80 | verified | category -> class chain checked against a press line |
| `PlacedObjectVtable` | main+0x32643d0 | verified | slot count and building vtable inheritance |
| `TimedUseObjectVtable` | main+0x32664f8 | verified | category -> class chain via 0x76c248 / 0x76bcc0 / GOT 0x3487198 |
| `StageGateObjectVtable` | main+0x3266e68 | verified | category -> class chain via GOT 0x34871a8 |
| `StoreChestObjectVtable` | main+0x3268000 | verified | press journal class values plus category chain |
| `BuildingVtableA` | main+0x327cf68 | verified | vtable slot counts and differing slots (+0x700, +0x790, +0x820) compared across the three |
| `BuildingVtableB` | main+0x327d8d8 | verified | vtable dump read |
| `BuildingVtableC` | main+0x327e248 | verified | see BuildingVtableA |
| `WorldGot` | main+0x3483b10 | verified | read by the camera wall check and terrain accessors |
| `CellRecordTablePtr` | main+0x3483b20 | verified | read in 0x128b80 |
| `PlayAreaPtr` | main+0x3484060 | verified | loaded by the per-frame play-area update |
| `WorldPtr` | main+0x34efc98 | verified | tiny block query functions and a live read |
| `PlacedObjectMap` | main+0x35616f0 | verified | house lookup 0x7716c0 walks it |

### Fields: The world: parts, placement, gimmicks

| Name | At | Sure | Evidence |
|---|---|---|---|
| `BuildRecord.object_key` | +0x8 (6 bytes) | verified | read by the building lookup and the build-done watch |
| `BuildRecord.active` | +0xe (1 bytes) | verified | read in the build watch |
| `BuildRecord.worker_chara` | +0x10 (2 bytes) | verified | read in 0x86e704 |
| `BuildRecord.start_time` | +0x18 (4 bytes) | verified | read in 0x86adb0 and 0x858bc4 |
| `BuildRecord.build_type` | +0x1f (1 bytes) | likely | seen in the stream reader's writes |
| `BuildRecord.build_state` | +0x20 (1 bytes) | verified | written by SetBuildState |
| `BuildRecord.scaffold_step` | +0x21 (1 bytes) | likely | read |
| `BuildRecord.flags` | +0x23 (1 bytes) | likely | read in the tick; written by the stream reader |
| `BuildRecord.worker_at_work` | +0x28 (1 bytes) | verified | only writers are 0x859540 and 0x8637a0; gate read at 0x86b108 |
| `Building.build_progress_time` | +0x38 (4 bytes) | verified | names come from the property reader 0x85fe9c |
| `Building.build_state` | +0x51 (1 bytes) | verified | property reader 0x85fe9c and SetBuildState |
| `Building.facing` | +0x53 (1 bytes) | verified | property reader 0x85fe9c |
| `Building.previous_fence_error_type` | +0x54 (1 bytes) | verified | property reader 0x85fe9c |
| `Building.previous_error_type` | +0x55 (1 bytes) | verified | property reader 0x85fe9c |
| `Building.build_record_index` | +0x59 (1 bytes) | verified | property reader 0x85fe9c |
| `Building.building_id` | +0x5a (1 bytes) | verified | property reader 0x85fe9c |
| `Building.front_building_id` | +0x5b (1 bytes) | verified | property reader 0x85fe9c |
| `BuildingObject.object_id` | +0x1e (2 bytes) | likely | vtable slots and 0x858760 init |
| `BuildingObject.progress` | +0x38 (4 bytes) | verified | written first in 0x86adb0 before every gate |
| `BuildingObject.step_timer` | +0x40 (4 bytes) | verified | read in the advance rule of 0x86adb0 |
| `BuildingObject.build_state` | +0x51 (1 bytes) | verified | static code reading of 0x865da4 |
| `BuildingObject.cancel_state` | +0x52 (1 bytes) | verified | 0x85b484..0x85b49c |
| `BuildingObject.requirement_result` | +0x55 (1 bytes) | verified | 0x86bc64 |
| `BuildingObject.scaffold_step` | +0x57 (1 bytes) | verified | advanced by 0x86adb0 |
| `BuildingObject.facility_slot` | +0x59 (1 bytes) | verified | 0x865e38 |
| `BuildingObject.presser_index` | +0x5e (1 bytes) | likely | 0x85b624 / 0x86313c |
| `GameMgr.flags10` | +0x10 (2 bytes) | verified | 0xb80c0 and writers; 45 readers unchecked |
| `PlayArea.player_blocks` | +0x10 (420 bytes) | verified | state and timer seen live |
| `PlayArea.nearest_out_counter` | +0x6a4 (4 bytes) | likely | read in the handler |
| `PlayArea.edge_bitmap` | +0x6b4 (2048 bytes) | likely | built next to the in/out bitmap |
| `PlayArea.in_out_bitmap` | +0xeb4 (2048 bytes) | verified | edited live: cleared words kept the player inside |
| `PlayArea.rebuild_request` | +0x16b4 (1 bytes) | verified | live write |
| `RayResult.hit_position` | +0x0 (16 bytes) | verified | 0xa2940 |
| `RayResult.face_plane` | +0x10 (32 bytes) | verified | 0xa2940 tests six full-cell planes at distance < 0.01 |
| `RayResult.t_in_subsegment` | +0x30 (4 bytes) | verified | 0xa2940 output |
| `RayResult.hit_cell` | +0x38 (6 bytes) | verified | 0xa2940 writes the selected cell |
| `RayResult.has_hit` | +0x3f (1 bytes) | verified | first static code reading instructions of 0x20080 |
| `Save.building_move_save_data` | +0x6bece0 (64 bytes) | verified | serializer fields |
| `Save.center_built_state` | +0x73ce82 (1 bytes) | verified | writer read in the static code reading code |
| `Save.dream_trip_return_stage` | +0x7416da (1 bytes) | verified | go and leave machines |
| `Save.moving_building_id` | +0x7416ea (1 bytes) | verified | serializer fields; setter/getter 0x5c3ac4 / 0x5c3b64 |
| `Save.cabinet_records` | +0xa0ee28 (6208 bytes) | verified | allocator 0x776540 |
| `Save.town_records_40` | +0xa2bb28 (2880 bytes) | verified | 0x99cac0 tail and 0x5da2a8 |
| `Save.build_records` | +0xa316a8 (768 bytes) | verified | serializer field names and the SetBuildState mirror |
| `Save.build_records_a316b0` | +0xa316b0 (768 bytes) | verified | 0x129b40 and 0x77706c walks |
| `Save.building_records` | +0xa4eac0 (3520 bytes) | likely | named only |
| `Save.house_save_data` | +0xa4f880 (8 bytes) | likely | build state writer |
| `Save.cloud_random_island_history` | +0xfe9702 (6 bytes) | verified | join snapshot reader |
| `Save.cloud_treasure_island_flag` | +0xfe9748 (1 bytes) | verified | flag getter 0x5c62e4 |
| `Save.zone_cells` | +0x12332f8 (1703936 bytes) | verified | read live; not stored in this form in save files |
| `Save.zone_cell_kind_slot0` | +0x123335c (1 bytes) | verified | same grid as zone_cells |
| `TravelPollStatus.countdown` | +0x10 (4 bytes) | likely | countdown function |
| `TravelPollStatus.requester` | +0x16 (1 bytes) | likely | vote setter guard |
| `TravelPollStatus.phase` | +0x17 (1 bytes) | verified | phase table and tally |
| `TravelPollStatus.requester_flag` | +0x18 (1 bytes) | likely | vote callers |
| `TravelPollStatus.vote` | +0x19 (1 bytes) | verified | 0x417bcc and 0x2df830 |
| `WorldItem.transform` | +0x10 (16 bytes) | likely | init 0x93df20 |
| `WorldItem.position` | +0x20 (16 bytes) | verified | 0x93f7c0 and vtable slot |
| `WorldItem.rotation` | +0x30 (16 bytes) | likely | static read |
| `WorldItem.object_id` | +0x60 (2 bytes) | verified | 0x93f7c0, 0x94016c |
| `WorldItem.index` | +0x80 (4 bytes) | likely | init |
| `WorldItem.touch_radius` | +0x88 (4 bytes) | verified | vt slot 0x9d0c2c |
| `WorldItem.flags` | +0x92 (2 bytes) | verified | 0x93df20, 0x93e89c, 0x947a88 |
| `WorldItem.claim` | +0x94 (1 bytes) | verified | 0x93f7c0, 0x218758 |
| `WorldItem.walkover_latch` | +0x95 (1 bytes) | verified | 0x93f348, 0x93f7c0, 0x227b08; nothing replicates it |
| `WorldItem.distance_flag` | +0x97 (1 bytes) | likely | static read |
| `WorldItemPool.entities` | +0x8020 (655360 bytes) | verified | pool census |
| `WorldItemPool.alive_markers` | +0xa8020 (32768 bytes) | verified | read by 0x947a88, 0x803698 |
| `ZoneCell.height_like` | +0x48 (1 bytes) | guess | values sampled on one save; meanings unknown |
| `ZoneCell.kind` | +0x64 (1 bytes) | verified | rebuild read statically; kinds 0, 2, 3, 5, 9 seen live |

### Hook sites: The world: parts, placement, gimmicks

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0xb8b18 | 0x94000532 |  | verified | the only caller of the play-area update 0xb9fe0 (caller scan) |
| main+0xba204 | 0x94045391 | `World::UpdatePlayArea` +0x224 | verified | per-player call of the zone measure 0x1cf048 (call site in the update loop) |
| main+0xba2b8 | 0x940454a2 | `World::UpdatePlayArea` +0x2d8 | verified | per-player call of the out-of-bounds handler 0x1cf540 (call site in the update loop) |
| main+0xbcde4 | 0xd10243ff | `Travel::TripRequestAct` +0x4 | likely | trip executor body (records from 0xbd5a0 / 0xbda20); offline fills the follower carry table R+0x7400f4 + i*0x14 (i < 5); online host skips the carry via 0x472460 (disassembly) |
| main+0x135a60 | 0x12800008 |  | verified | contents notice kind 6 with the object id; only caller is 0x17ccbc (caller scan) |
| main+0x1707c0 | 0x91404008 |  | likely | (GM+0xc0 queue, building row u16 +10, position adjusted by facing) != 0 when a structure job for that id and position is still queued; gates the tick (read in the tick gates) |
| main+0x17ccbc | 0xd503237f |  | likely | block-write function (body not read); raises the kind-6 contents notice via 0x135a60; its result is what 0x12f334 returns (call only) |
| main+0x1ceaa0 | 0xf0019c88 |  | verified | (PA): memsets the in/out bitmap PA+0xeb4, sets a bit for every out cell by kind, builds the edge bitmap PA+0x6b4; clears PA+0x16b4 at 0x1cef2c (early-outs on [GOT 0x3561710]+0x98/+0x12 and [[0x3483bc8]]+0x327d44 in a -0xf range; rebuild ran live) |
| main+0x1cf048 | 0xd503237f |  | verified | (PA, &dir, &dist, ?, pp, cellx, cellz, pos): dist = 0 if the player's cell is out, else distance to the nearest out cell edge among 8 neighbours (read in the code; out cell test uses the bitmap PA+0xeb4) |
| main+0x1cf540 | 0xd503237f |  | verified | out-of-bounds handler: dist < 1 block -> lock + fade (0x4074e4(p,5)), notice bank 5123 entry 0xd7, state 2 waits 5 s, state 3 pulls back with 0x4e794c (site 0x1cf810) (body read; states and pull-back seen in a recorded run) |
| main+0x1cf6c4 | 0x94230137 | main+0x1cf540 +0x184 | verified | shows the out-of-bounds notice (also reached through state 1 at 0x1cf898) (read in the handler) |
| main+0x1cf810 | 0x940c604f | main+0x1cf540 +0x2d0 | verified | state 3 release: builds a request and calls the pull-back 0x4e794c with *(GOT 0x3484100) (call site read in the handler; the spot reached seen live) |
| main+0x1f0f40 | 0xd503237f |  | verified | (grid, &pos, w2) visitor -> 0; else scans the 5x5 cells around pos for blocks whose kind (table GOT 0xc18) has bit 1 and that 0x45f40 finds; w2 = 0 returns 1 at the first, w2 = 1 calls 0x1f1200 on each (changes blocks) and counts (disassembly) |
| main+0x2041bc | 0x7940844a |  | verified | (world, rec, xform, flags) placement check, 0 = free; 1 height > 0x80; 2 object count over 0xc5800 (0xc8000 flagged); 9 solid/occupied cell; 0xb missing chunk or no floor or entry 0x185; returns 0 when xform+0x42 bit 10 set (static code reading) |
| main+0x2111c0 | 0x90019a88 |  | guess | (obj *(main+0x34efc98)) called by the host in the themed request tail; earlier notes said it kicks the move, which was corrected (called from the 0x99cac0 tail; body not read) |
| main+0x211de0 | 0xd503237f |  | verified | (world, rec, ..., flags) real placement: re-checks 0x2041bc unless flagged; as visitor sends the placement to the host (0x2cb584); as online host broadcasts (0x3f4344); writes via 0x17ccbc (listing) |
| main+0x2fbe78 | 0x90018c48 |  | verified | (status, dt) own status only, phase 2 or 4: +0x10 -= dt; at <= 0 phase 2 -> 3, 4 -> 5, +0x10 = 0, sync kind 0x21; writes no vote (static code reading code read) |
| main+0x539620 | 0xd503237f |  | likely | member grant reply handler: w1 bit 0 = grant; clear -> 0x539754 (refused), set -> 0x53965c (sync give-back when NM+0x4d25b4 - 1 <= 4 then 0x539754, else take at 0x539adc) (listing; reply layout +0 packed cell, +0xc kind, +0x10 slot) |
| main+0x7e7558 | 0xf9416908 | `Gimmick::GimmickClassInteract` +0x178 | verified | vt+0x2d0(gimmick, 0xff, 1, 1): try to take the gimmick's ownership (static read) |
| main+0x7e76c0 | 0xf9400268 | `Gimmick::GimmickClassInteract` +0x2e0 | verified | ownership refused: vt+0x60 true returns quietly, else the 'another participant is using this' notice 0x10d (static read) |
| main+0x7e785c | 0x97e9cb09 |  | likely | owner-slot read site in a gimmick class (owner byte at +0x20+slot) (named with 0x7689ac) |
| main+0x86b108 | 0x900160c9 | `Build::BuildTickState7` +0x358 | verified | gate: rec+0x28 == 0 && step != 0 && flags bit 2 clear returns, so a step past 0 needs the worker at work (read in the tick) |
| main+0x95137c | 0x97db98d2 | `World::PlacedBuildingCellBox` +0xa4 | verified | bl IsVisitor inside the placed-building cell box (w0 read only by tbnz at 0x951384; both later paths overwrite x0 at 0x951418 / 0x95142c) (arms and readers of w0 read) |
| main+0x951380 | 0x36000458 | `World::PlacedBuildingCellBox` +0xa8 | verified | return of the IsVisitor call in the placed-building box (ret 0x951380, word 0x36000458, tbz w24,#0,0x951408) (the next instruction reads w0) |
| main+0x99ae98 | 0xd503237f |  | verified | temporary trip island go machine (state byte +4, states 0..0x1a); state 1 stores current stage in R+0x7416da (unless 0x11), offline away from 0xc files a move to stage 0xc, online goes to state 2 and builds in place (whole machine read; see note 'temporary trip island trip machines') |
| main+0x99bea8 | 0xd503237f |  | verified | temporary trip island leave machine (state byte +8, states 0..8); state 0 offline files a move home; online a non-host sends island message 5 and the host runs 0x9a0144; state 7 visitor sends type 7 (whole machine read (re-read after the first pass)) |
| main+0x99cd14 | 0x39406108 | `Travel::IslandRequestMachine` +0x254 | verified | tail test: visitor and GM+0x18 in {0xc,0x11} -> clear the 40 records flagged at +0xe bit 0 with 0x5da2a8 (local reset, not a hand-back) (tail of the themed request read whole; on the host the tail calls 0x2111c0 instead) |
| main+0x99ce68 | 0x710046df |  | likely | inline Cloud stage test found after widening the scan; in the temporary trip island request code (read by hand) |


### Functions: Terrain and cells

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Terrain::GetBlockId` | main+0x17d7c | verified | static code reading and read live |
| `Terrain::RayCellHit` | main+0x20080 | verified | first static code reading instructions and caller 0x2dba5c (x0=sp+32, x1=x29-48, w2=0x20) |
| `Terrain::GetBlockClassByShortXyz` | main+0x20ab0 | verified | batch static code reading |
| `Terrain::GetBlockIdShortXyz` | main+0x21ff4 | verified | static code reading code |
| `Terrain::CellToPlacedObjectRecord` | main+0x577fc | likely | static code reading |
| `Terrain::CellCollisionGeometry` | main+0x9ed1c | verified | static read of geometry code |
| `Terrain::BuildSpecialCellShape` | main+0xa2330 | verified | validators static code reading; slope names inferred from geometry tests, not type names |
| `Terrain::RayVsCellRange` | main+0xa2940 | verified | static code reading |
| `Terrain::RayVsCellGeometry` | main+0xa30a0 | verified | static code reading |
| `World::PlaceBlock` | main+0x12f334 | verified | body read |
| `Terrain::SetBlock` | main+0x137e20 | verified | static code reading of dig caller regions read |
| `Terrain::KairikiPartsSend` | main+0x4124f8 | guess | listed among sender sites |
| `World::ResolveTargetCell` | main+0x42aac8 | verified | 0x42abe4..0x42ac48 |
| `Terrain::CountMudBlock` | main+0x6520e0 | verified | read in full |
| `Terrain::CountMudPart` | main+0x652880 | verified | read in full |
| `Terrain::GetBlockClassByXyz` | main+0x6ea1e0 | verified | batch static code reading |
| `World::RemoveBrokenDigCell` | main+0x980ca0 | verified | callers read |
| `Terrain::GetCellFlagByBlockId` | main+0x9c16c0 | verified | static code reading; terrain-vs-placed-object split likely, not full collision |

### Globals: Terrain and cells

| Name | At | Sure | Evidence |
|---|---|---|---|
| `TerrainShapeOrientation` | main+0x2803640 | verified | read in 0xa2330 |
| `BlockClassBytes` | main+0x355cbc6 | likely | flag 4 tests it and computes a surface height from the same-class cell above; earlier solidity reading was wrong |
| `BlockCollisionFlags` | main+0x355d3c6 | verified | static code reading 16-bit read in 0x9ed1c; live ids 2, 22, 53, 81 had flags 3 |
| `BlockMetadata` | main+0x355e3c6 | verified | read statically |
| `CleaningSkipCounter` | main+0x35659f4 | likely | gate read |

### Fields: Terrain and cells

| Name | At | Sure | Evidence |
|---|---|---|---|
| `World.cell_base_ptr` | +0x6000018 (8 bytes) | verified | both block query functions and a live read |
| `World.chunk_map_ptr` | +0x6000030 (8 bytes) | verified | both block query functions and a live read |
| `World.chunk_flag_table` | +0x6001038 (8 bytes) | verified | 0x17f560 read statically |

### Hook sites: Terrain and cells

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x17c520 | 0xd503237f |  | verified | 0x798-byte function, 10 callers (0x59dd78, 0x5a60e0, 0x5a6780, 0x7dd188 ...), 15 callees; called by the kind-0x52 world mutation helper (call graph) |
| main+0x17f560 | 0x90019b88 |  | verified | (x,y,z) per-cell flag: chunk pointer at [world+0x6001038+chunk*0xc040], returns byte2 bit4 of the packed record (static code reading code read; meaning unknown) |
| main+0x1f4170 | 0xd503237f |  | guess | optional test used for placed-object ids (0x486..0x7ff) in 0x9c16c0 (named in the static code reading) |
| main+0x203c48 | 0xd503237f |  | verified | (world x0, w2 x, w3 y, w4 z, w5 option, w7 fluids flag) bool replaceability/passability; empty/out-of-range -> (option8^1)&1; solid id -> BlockMeta bit11 (static read of the validators) |
| main+0x2057b8 | 0xd503237f |  | verified | item/object footprint check: rotates dims by direction; errors 1 (y extent>128), 2 (object capacity), 11 (missing chunk/ground), 12 (invalid table); delegates 0x204a60 (static read) |
| main+0x20b960 | 0x900193c9 |  | verified | 0xd60-byte function with a static-init style guard; 2 callers (0x59dd78, 0x5a1280) (call graph) |


### Functions: Environment, weather and time

| Name | At | Sure | Evidence |
|---|---|---|---|
| `TimeMgr::ReadStageClock` | main+0x4248c | likely | called by 0x86adb0 step 1 |
| `TimeMgr::SplitGameClock` | main+0x1145fc | likely | arithmetic read; field meanings likely |
| `Contents::ActEnvPreset8fc` | main+0x12bb94 | verified | read in the code |
| `Env::GetEnvironmentLevel` | main+0x58042c | verified | read in the code |
| `Env::SetEnvironmentLevel` | main+0x5804ec | verified | setter twin of 0x58042c |
| `Env::UpdateEnvironmentLevel` | main+0x63d32c | verified | called at the end of each comfort tally pass; skips visitors and stage type 4; 0x11374ac |
| `Env::GetEnvironmentPoints` | main+0x64de60 | verified | bonus index 0x988464(*(0x3561900)+0x2f3cb0) |
| `Env::EnvironmentLevelFromPoints` | main+0x64e040 | verified | table slot 0x7c, row +0x26 == stage; stage 1 thresholds 0,1,9,26,52,77,100,120,140,160; lower set likely hysteresis |

### Fields: Environment, weather and time

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Save.time_zone_override` | +0x4a4403 (1 bytes) | verified | phase 1 -> 0x1f9e68: zone 1..7 sets daytime to midpoint and freezes the clock, zone 0 resyncs; then phase 2 |
| `Save.fast_forward_state` | +0x4a4404 (1 bytes) | verified | set by script command 0x12bc64 and quest effect 0x1223a4 |
| `Save.development_level` | +0x741494 (32 bytes) | verified | getter 0x58042c, setter 0x5804ec; visitor copy at R+0x1718490+stage; shared island copy at R+0xfd84a7 |
| `Save.cloud_offering_effect` | +0xfd8496 (1 bytes) | verified | kind 0x17 reader |
| `Save.cloud_environment_level` | +0xfd84a7 (1 bytes) | verified | kind 0x16 reader |
| `Save.last_rollover_year` | +0x13d3640 (2 bytes) | verified | written by the rollover |

### Hook sites: Environment, weather and time

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x1f7c04 | 0x94000977 | `TimeMgr::Update` +0x24c | verified | only call of 0x1fa1e0 (a visitor takes the host's time); in the unfrozen branch only, so a received time waits while the clock is frozen (disassembly) |
| main+0x1f8840 | 0xd503237f |  | verified | (W, group, s0): v = 0x978380(*(0x3561900)+0xadcd8); picks the table 1578 row (slot 0x241) for the area group with the largest threshold <= v; weighted draw among 4 ids (weights +1..+4 among ids +5..+8) |
| main+0x1f8a70 | 0x39406108 |  | likely | weather roll: in stage 0xc a roll of 3 becomes 2 until function 0x3d is unlocked (0x1f8e48 is the twin) (hand pass chunk B) |
| main+0x1f8f14 | 0x52980008 |  | likely | wraps a clock difference across the day boundary (used by the build progress) (called by 0x86adb0 step 1) |
| main+0x1f8f9c | 0xd503237f |  | verified | time zone change; with 0x1f9140 the real-clock resync (listing) |
| main+0x1f9e68 | 0xd503237f |  | verified | phase R+0x4a4402 == 1: waits for the fade (0xa9ff4c(0)); zone 1..7 -> 0x1f8f9c, zone 0 -> 0x1f9140(C, 5); sets phase 2, fades in (0xa9fa34); phase 2 returns to 0 (disassembly) |
| main+0x1fa1e0 | 0xf0019b28 |  | verified | visitor apply, only when C+0x3c is set: compares received time with own (0x112b0c0); within +-120 s sets catch-up rate C+0xac to 0.5..1.5, otherwise snaps m_daytime and date and sets the rate 1; clears C+0x3c (disassembly) |
| main+0x1fa474 | 0xd503237f |  | verified | fires the daily reset 0x1facd4 when m_daytime crosses the tuning value 18000 s (05:00) (tuning block +0 +0x8 = 18000 (#12274)) |
| main+0x1fa6e4 | 0xd503237f |  | verified | (C, days): m_elapsedDays += days, stores the new local date, fast forward state 1 -> 2, clears R+0x13d40d5 on GM+0x8f bit3 (read in the code) |
| main+0x1fb4c0 | 0x39400048 |  | verified | kind 0x23 serializer: sends y/m/d/h/m/s derived from m_daytime; returns without writing for an all-zero or 1970-01-01 09:00 clock; reader 0x1fb6ec (called from applier 0x548e60) always reads six u16 and writes C+0x30..0x3b, sets C+0x3c = 1 (disassembly) |
| main+0x1fbbf4 | 0xd0019b28 |  | verified | (W): applies a pending W+0x4; else every 1800 s of game time (or on area change), when unlocked and not a visitor, rolls with 0x1f8840(W, group, 10.0) (1800 s = tuning +0x20 +0x5b0) |


### Functions: UI, menus and key guides

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Ui::PlayCueById` | main+0xb5960 | likely | call from the level applier and its lookup in the UI owner list |
| `Ui::TipReshowTick` | main+0x10d16c | verified | static code reading |
| `Ui::GetMissionValue` | main+0x10f180 | verified | read in the code; 0x10eea0 and menu code call it |
| `Contents::ActTip834` | main+0x12b8a0 | verified | read in the code |
| `Talk::TalkMenuOptionsHeldItem` | main+0x4b3988 | verified | pseudo-code read by the lead |
| `Talk::TalkMenuOptionsBagScan` | main+0x4b3b80 | likely | body read by an assistant pass |
| `Talk::TalkMenuOptionsCreature` | main+0x4b48e4 | likely | body read by an assistant pass |
| `Talk::TalkMenuOptionsCreatureNear` | main+0x4b4ad4 | likely | body read by an assistant pass |
| `Save::SetStoredTipId` | main+0x5fa240 | verified | read |
| `Save::GetStoredTipId` | main+0x5fa258 | verified | read |
| `Save::ClearStoredTipId` | main+0x5fa260 | verified | read |
| `Ui::PlayReportMission` | main+0x655564 | likely | read in the code |
| `Ui::RequestQueueIdlePredicate` | main+0x6f59bc | verified | read; table's consumer not located |
| `Ui::GetSpriteSheet` | main+0x9125e0 | verified | called before the sprite-record lookup |
| `Ui::UiSceneFrame` | main+0x9154a8 | verified | static code reading |
| `Ui::SelectSlotViewBlock` | main+0xa074c0 | verified | 0xa07530..0xa07570 |
| `Ui::FindChildElement` | main+0xa6f92c | verified | runtime probe |
| `Ui::GetScreenPlayerIndex` | main+0xa6fd58 | verified | used to find whose bag to act on |
| `Ui::SetPaneVisible` | main+0xa7b720 | verified | static read |
| `Ui::SetPaneSprite` | main+0xa7bba0 | verified | callee of the icon-id setter; UV copy read in the code, effect seen in a live run |
| `Ui::SetPaneIconById` | main+0xa7c05c | verified | icon table at data table +0x10b0, row +8 = {u32 sprite id, u16 sheet id}; seen working in a live run |
| `KeyGuide::SetKeyIconLarge` | main+0xa7ca28 | likely | named beside 0xa7dbcc |
| `Ui::SetPanePictureB` | main+0xa7cc40 | verified | static read |
| `Ui::SetKeyGuideIcon` | main+0xa7dbcc | verified | used by the sort feature the same way; seen working in a live run |
| `Ui::SetPanePhotoFromLayout` | main+0xa7e4c0 | verified | call graph |
| `Ui::AddScreenAction` | main+0xa85ab0 | verified | read statically |
| `Ui::RemoveScreenAction` | main+0xa85ce0 | verified | read statically |
| `Ui::ListSetupWithCapacity` | main+0xa86a64 | likely | call from OptionsSetup |
| `Ui::GetGridListModel` | main+0xa86c5c | verified | seen in a live run |
| `Ui::IsScreenBusy` | main+0xa88ff0 | verified | read |
| `Ui::CloseTopScreenMessage` | main+0xa89120 | verified | read |
| `Event::IsEventSlotReady` | main+0xa89480 | verified | static code reading |
| `Ui::ShowTipMessageBox` | main+0xa8a8b0 | verified | image words and static code reading body; same guard as 0xa8cc30 |
| `Ui::PointerUiShow` | main+0xa8c828 | verified | static code reading code read |
| `Ui::PointerUiSetState` | main+0xa8c8b4 | verified | static code reading code read |
| `Ui::PointerUiIsShown` | main+0xa8c910 | verified | static code reading code read |
| `Ui::PointerUiSetVisible` | main+0xa8c9b8 | verified | static code reading code read |
| `Ui::SelectSlotEntryRange` | main+0xa8cb44 | verified | 0xa8cb44..0xa8cc28 |
| `Ui::ShowTipQueued` | main+0xa8cc30 | verified | first words in the image (tst w0,#0xff; b.eq; ret) and the static code reading body; no caller passes ids 0x1cb..0x1cd as an immediate |
| `Ui::CloseTipById` | main+0xa8cd70 | verified | listing |
| `Ui::RefreshItemBar` | main+0xa8e724 | likely | called after whole-bag writes at 0x2268bc and 0x22a2e8 |
| `Ui::ShowNotice` | main+0xa8fba0 | verified | called with the immediate before it in ~30 gimmick functions |
| `Ui::BuildCreatureLogList` | main+0xa97ba0 | verified | Craft Anything read |
| `Ui::StartFade` | main+0xa9fcc4 | verified | disasm |
| `Ui::IsFadeUp` | main+0xa9ff4c | guess | disasm; meaning guessed |
| `Ui::UnlockAreaListReader` | main+0xabe560 | likely | hand pass, likely |
| `KeyGuide::HideKeyGuide` | main+0xe577e4 | verified | read statically |
| `KeyGuide::ShowKeyGuideSet` | main+0xe60be4 | verified | widget from [0x3483fb8]+0x18 |
| `Ui::ItemBarUpdate` | main+0xe72100 | likely | call chain from 0xa8e724 |
| `Ui::RefreshGrid` | main+0xe75028 | verified | seen working in a live run |
| `KeyGuide::FillCrossKeyGuideA` | main+0xe77900 | verified | static plus live |
| `KeyGuide::FillCrossKeyGuideB` | main+0xe77dc0 | verified | static plus live |
| `Ui::AppMissionRowBuilder` | main+0xe8efe0 | verified | read in the code |
| `Ui::CountUtf8Chars` | main+0xe90b20 | verified | read in the code |
| `Ui::KeyboardResultPostProcess` | main+0xe90e80 | verified | read in the code |
| `Ui::SelectorPageRequest` | main+0xe980c0 | verified | the container page selector has callback 0xff19bc at +0x18 and screen at +0x20; with one entry nothing changes and the callback does not run |
| `Ui::ListSetCursor` | main+0xe993a0 | verified | read in the code |
| `Ui::ListSetFirstRow` | main+0xe99784 | verified | read in the code |
| `Ui::UiBaseCtor` | main+0xeade5c | verified | class table |
| `Ui::UiLayerTest` | main+0xeaf900 | likely | read |
| `Ui::BigUiClass3Ctor` | main+0xebd9f8 | verified | class table |
| `Ui::PointerSpriteFrame` | main+0xebf7e0 | verified | static read and an observed offset at 1440p |
| `KeyGuide::KeyGuideWidgetCtor` | main+0xec4958 | verified | static read |
| `KeyGuide::KeyGuideClear` | main+0xec4fc0 | verified | disassembly |
| `KeyGuide::KeyGuideFillTail` | main+0xec5160 | verified | call graph |
| `KeyGuide::KeyGuideLayout` | main+0xec54a0 | verified | static read |
| `KeyGuide::FillKeyGuideSet` | main+0xec5de0 | verified | called by the widget; hooking entry confirmed in a live run |
| `KeyGuide::KeyGuideFillFromEntries` | main+0xec61e0 | verified | called twice from 0xe75b6c |
| `KeyGuide::KeyGuidePromptCtor` | main+0xec643c | verified | class table |
| `KeyGuide::KeyGuidePartFinish` | main+0xec6640 | likely | call after the inline site 0xec69b4 |
| `KeyGuide::KeyGuideFillPart` | main+0xec6800 | verified | static and runtime |
| `Ui::GridCellCtor` | main+0xed18bc | verified | class table and element table |
| `Ui::GameShareLayoutVariant` | main+0xed4620 | verified | 0xed4638..0xed4708 |
| `Ui::PcTopMenuCtor` | main+0xefd128 | verified | static |
| `Ui::SetPcLockBit` | main+0xefe124 | verified | read |
| `Ui::PCMenuList` | main+0xefee60 | guess | census, meaning not read |
| `Ui::PcMenuTileTest` | main+0xeff7a0 | verified | static code reading |
| `Ui::IsPcTileUnlocked` | main+0xeff9a8 | verified | static code reading and bytes |
| `Ui::ClearPcLockBit` | main+0xf01770 | verified | asm |
| `Ui::ShopPane` | main+0xf0f870 | verified | listing |
| `Ui::MultiplayerMenuBuildRows` | main+0xf25560 | verified | call list |
| `Ui::MultiplayerMenuEntries14to16Available` | main+0xf25d8c | verified | listing; sites 0xf25db8 / 0xf25dec |
| `Ui::MultiplayerMenuEntryAvailable` | main+0xf25e60 | verified | listing |
| `Ui::MpMenuSetState` | main+0xf266d0 | verified | listing |
| `Ui::MpMenuReadResult` | main+0xf26824 | verified | listing |
| `Ui::LinkPlayMenuMode` | main+0xf27f54 | verified | 0xf27f64..0xf27f78; 0xf2ade0..0xf2ae00 |
| `Ui::LinkPlayScreenStateEntry` | main+0xf282a8 | verified | listing |
| `Ui::LinkPlayScreenCloseHandler` | main+0xf2a0d4 | verified | listing |
| `Ui::CreatureLogScreenCtor` | main+0xf99270 | likely | callers of 0xa85ab0 |
| `Ui::RequestsAppBuilder` | main+0xfa9d20 | verified | hand pass of fa9e04, fa9ec0, faa400, fab944 |
| `Ui::BuildMissionList` | main+0xfaa240 | likely | caller of FlagRequestWaitQuests |
| `Ui::MemberScreenCtor` | main+0xfb7438 | verified | ctor/vtable pair |
| `Ui::PauseMenuSetState` | main+0xfb8f58 | verified | listing |
| `Ui::PauseMenuStateEntry` | main+0xfb9ea0 | verified | listing |
| `Ui::SaveQuitAvailable` | main+0xfba958 | verified | 0xfba958..; 0xfbacb4..0xfbacc4 |
| `Ui::PauseMenuDialogResult` | main+0xfbbfe0 | verified | listing |
| `Ui::FirstTimeMapGate` | main+0xfc7170 | verified | hand read |
| `Ui::SaveAndQuitAction` | main+0xfc7fac | verified | listing |
| `Ui::MainMenuUpdate` | main+0xfc97fc | verified | 0xfcb984..0xfcb9ac |
| `Ui::BagFamilyClass9eCtor` | main+0xfe55a4 | verified | element table counts |
| `Ui::BagFamilyClass9fCtor` | main+0xfe7838 | verified | element table counts |
| `Ui::BagFamilyClass9cCtor` | main+0xfea13c | verified | element table counts |
| `Ui::BagFamilyClass9aCtor` | main+0xfead88 | verified | element table counts |
| `Ui::BagFamilyClass166Ctor` | main+0xfeb5c4 | verified | element table counts |
| `Ui::ListRowClass6aCtor` | main+0xfec2e8 | likely | class table counts |
| `Ui::SetItemWidgetCount` | main+0xfec780 | verified | 0xfec9bc..0xfeca3c |
| `Ui::GetHudSlotObject` | main+0xff121c | likely | read in the refresh path |
| `Ui::CreateUiElement` | main+0x1031be0 | verified | jump target = 0x1031c6c + 4*entry; bag class 0x8d -> ctor 0xfed834 size 0x1a8, options class 0x5c -> 0x100573c size 0x390 cross-checked |
| `Ui::UiSecondBaseCtor` | main+0x1039090 | verified | class table |
| `Ui::BigScreen84Ctor` | main+0x1039300 | verified | class table |
| `Ui::ScreenMgrGuestStep` | main+0x103de34 | verified | 0x103dfac..0x103e024 |
| `Ui::RefreshMap` | main+0x1042fa8 | verified | callers listed |
| `Ui::TextEntryRequestObject` | main+0x104e4e0 | verified | polled by 0x103a7e0 |
| `Ui::ShowSystemError` | main+0x112e4e0 | verified | read in code |
| `Ui::KeyboardStartAsync` | main+0x11314b0 | verified | ran in a recorded run of the craft search work (frames keep presenting; pad input still reaches the game) |
| `Ui::KeyboardFinish` | main+0x1131680 | verified | read in the code |
| `Ui::KeyboardIsBusy` | main+0x11316d0 | verified | see 0x11314b0 |
| `Ui::IsKeyboardDoneOk` | main+0x11316e0 | verified | read in the code |
| `Ui::ShowKeyboardBlocking` | main+0x1131700 | verified | game frames freeze while it runs (as for the island name); clears buf/size globals on return |
| `Ui::PumpSystemNotifications` | main+0x1131840 | verified | loop inside 0x1131700 |
| `Ui::BuildPresetKeyboard` | main+0x1141f00 | verified | header = text type 0x25 via 0x248338; on OK copies UTF-8 result into inout (clamped size-1, NUL) |
| `Ui::BuildCustomKeyboard` | main+0x1142190 | verified | flag -> cfg +0x3bc / +0x3b8; initial text = inout |
| `Ui::GetSpriteRecord` | main+0x24ec2c0 | verified | root +0x20 count, root +8 array, id at record +0x48; checked in a live run |

### Globals: UI, menus and key guides

| Name | At | Sure | Evidence |
|---|---|---|---|
| `PcTileAbilityJumpTable` | main+0x283bbe6 | verified | bytes read |
| `MpMenuCloseMessageTable` | main+0x283be70 | verified | jump-table decode of the close handler |
| `MpMenuMessageTextTable` | main+0x283bf5e | verified | jump-table decode of the message shower 0xf2e200 |
| `MpMenuAnswerStateTable` | main+0x283bfd2 | verified | jump-table decode |
| `UiFactoryJumpTable` | main+0x283c740 | verified | used by the UI element factory 0x1031be0 |
| `TabBarStateAnimationTable` | main+0x283d314 | verified | read statically |
| `PcTileTextIds` | main+0x283d6d8 | verified | image table; bank as the source likely |
| `CrossKeyGuideButtonToSet` | main+0x283eb30 | verified | B never has a set |
| `KeyboardModeSwitchTable` | main+0x2849573 | verified | see KeyboardJob |
| `KeyboardModePerLanguageTable` | main+0x2849878 | verified | used by the custom keyboard builder |
| `UiBaseClassVtable` | main+0x33329b8 | verified | class table |
| `BigUiClass3Vtable` | main+0x3333078 | verified | class table |
| `QuantityPickerVtable` | main+0x33332b8 | verified | class table |
| `KeyGuideWidgetVtable` | main+0x33336a8 | verified | class table |
| `KeyGuideWidgetVtable_3333740` | main+0x3333740 | verified | slot 11 = 0xec4fc0 |
| `KeyGuidePromptVtable` | main+0x33337d0 | verified | class table |
| `GridCellVtable` | main+0x33342b0 | verified | class table |
| `LargestUiClassVtable` | main+0x3337430 | verified | class table |
| `BigUiClass11cVtable` | main+0x3337c18 | verified | class table |
| `TravelVoteUiVtable` | main+0x3337e98 | verified | caller list of 0x417bcc |
| `CrossKeyGuideVtable` | main+0x3338368 | verified | +0x8 animation player, +0x68 layout part ([part+8] is the layout source for 0x9132fc), +0xa4 u32 set shown, +0xa8 u8 picks the set's second animation |
| `BigUiClass72Vtable` | main+0x33386c8 | verified | class table |
| `BigUiClass9Vtable` | main+0x3338b48 | verified | class table |
| `UiClassB5Vtable` | main+0x3339a20 | verified | class table |
| `CreatureLogScreenVtable` | main+0x3339bd0 | verified | class table |
| `MemberScreenVtable` | main+0x333a560 | verified | ctor and vtable read |
| `ListRowClass6aVtable` | main+0x333b950 | verified | class table |
| `BigScreen84Vtable` | main+0x333cd40 | verified | class table |
| `UiSecondBaseVtable` | main+0x333ce98 | verified | class table |
| `UiManagerPtrPtr` | main+0x3483fb8 | verified | seen in a live run |
| `PcTileElementIds` | main+0x34a43c0 | verified | image read |
| `KeyboardTextCheckHolder` | main+0x34a6000 | verified | read in the custom keyboard builder |
| `KeyboardMode` | main+0x34c3830 | verified | read in the code |
| `PendingTipId` | main+0x34efd5c | likely | read |
| `MapStatePtr` | main+0x3561960 | likely | tail of the ability set command |
| `MissionManagerPtr` | main+0x3565168 | likely | named in the requests note |
| `KeyboardBusyFlag` | main+0x36cae0e | verified | read in the code |
| `KeyboardResult` | main+0x36cae10 | verified | read in the code |
| `KeyboardBufferPtr` | main+0x36cae58 | verified | read in the code |
| `KeyboardSize` | main+0x36cae60 | verified | static read |
| `KeyboardOptionsBlock` | main+0x36cbb30 | verified | request functions copy the caller opts here (null -> {0,0,0, min 1/max 1}) |

### Fields: UI, menus and key guides

| Name | At | Sure | Evidence |
|---|---|---|---|
| `CrossKeyGuide.set_shown` | +0xa4 (4 bytes) | verified | any set shows the action's text because the fill writes all three text boxes |
| `KeyGuideWidget.entries` | +0xb0 (24 bytes) | verified | runtime key-guide fills |
| `KeyGuideWidget.set_byte` | +0xf0 (1 bytes) | verified | live probe; disassembly 0xec50dc..0xec50e4 and 0xec623c |
| `Pane.kind` | +0x112 (1 bytes) | verified | read in a live run |
| `Pane.texture_record` | +0x1b0 (8 bytes) | verified | written by the sprite setter |
| `Save.mission_ui_pre_state` | +0x4a4200 (256 bytes) | likely | save tree names; role from the mission UI |
| `Save.pre_mission_for_ui` | +0x4a4300 (256 bytes) | likely | save tree names; role from the mission UI |
| `Save.tutorial_history` | +0x6d7df5 (1004 bytes) | verified | 0xa8cc30 / 0x5d1620 / 0xf75990 |
| `Save.effect_command_record` | +0x972ba0 (512 bytes) | verified | read |
| `SpriteRecord.name` | +0x0 (64 bytes) | verified | read from live memory |
| `SpriteRecord.size_x` | +0x42 (2 bytes) | verified | read from live memory |
| `SpriteRecord.id` | +0x48 (2 bytes) | verified | read from live memory |
| `SpriteRecord.quad_ptr` | +0x50 (8 bytes) | verified | read from live memory |

### Hook sites: UI, menus and key guides

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0xe88bd4 | 0x940ab7e4 | `Shop::GrantPurchase` +0x1dc | likely | a site inside 0xe889f8 (earlier notes listed it as a function) (function-start table) |
| main+0xebf93c | 0x2d548660 | `Ui::PointerSpriteFrame` +0x15c | verified | after the x,y conversion (s8 = y at 0xebf934, s9 = x at 0xebf938); canvas coordinates are 1920x1080 pixels while the ray uses the render size (static read) |
| main+0xec59dc | 0xd63f0100 |  | likely | calls the layout pass 0xec54a0 (x19 = widget) (caller of the part fill) |
| main+0xec697c | 0xf94013e9 |  | verified | link in the runtime text chain that draws a key guide label: 0xa81f80 < 0xa80c84 < 0xa80868 < 0xec697c < 0xec59e0 < 0xec61b0 < 0xf6fb84 < 0x102fbb4 (text probe on 0xa81f80 saw this call chain) |
| main+0xec69b4 | 0xaa1303e0 | `KeyGuide::FillKeyGuideSet` +0xbd4 | likely | inline site where key guide prompt text is built (text 0xa8 via 0xf35f20 with a string argument) (from the search-prompt flow) |
| main+0xf2ac44 | 0xd503237f |  | verified | entries 1..13 select (jump table 0x283beee); 6: FriendInventory sender 0xe791b4(obj, 1), 0xf266d0(this, 0x48), 0xf252c0(.., 6); 8/9/10/11 -> states 0x2a / 0x2b / 0x40 / 0x41; 12 -> request {0xe, 12, flag 0x531e64 / 0x531eb0} via 0xf280b0 (listing) |
| main+0xf2dd14 | 0xd503237f |  | verified | maps method selection 0 to state 0xc -> 0xe8170c(0) and selection 1 to state 0xb -> 0xe8170c(1) (0xf2dd14..) |
| main+0xf2e200 | 0xd503237f |  | verified | multiplayer screen: shows message at +0xb0 and picks the next state from the answer by previous state (tables 0x283bf5e / 0x283bfd2) |
| main+0xf51fe0 | 0xd503237f |  | likely | entries 14 / 15 / 16 select (from 0xf4d2e8): available -> 0xf4d354(this, 6 / 7 / 8, 2); unavailable -> a message (kind 0x44, ids 0x19 for 14 / 15, 0x11 for 16); state 6 / 7 opens class 0x80 (listing; state-to-class link likely) |
| main+0xf565e0 | 0xd503237f |  | verified | class 0x12c ctor: the largest UI object (0x14f38 bytes, vtable 0x3337430) (class table) |
| main+0xf59b20 | 0xd503237f |  | verified | class 0x11c ctor (0x3110 bytes, vtable 0x3337c18) (class table) |
| main+0xf5ea78 | 0xd503237f |  | verified | vote UI frame: while +0xca reads the poll state *(*(main+0x3483b58)+0x4d25b4); state - 1 >= 5 (poll over) -> 0xa89120 and clears +0xca/+0xcc/+0xc4/+0xc0, +0xb8 = 0xff; in busy mode (+0xcb = 1) waits 0xa89480(0,0) then queues the prompt itself (read) |
| main+0xf5f408 | 0xd503237f |  | likely | vote callback from ui+120 event 7; votes yes = (selection+152 != 0) via 0x417bcc, or ui+0xc9 if status+0x18 set; runs only while ui+188 == 2; a pick, no timeout path (static code reading code read) |
| main+0xf626bc | 0xb940a408 |  | verified | starts the animation for the set shown (table 0x283dad8) (static) |
| main+0xf68920 | 0xd503237f |  | verified | class 0x72 ctor (0x3a30 bytes, vtable 0x33386c8) (class table) |
| main+0xf6acc0 | 0xd503237f |  | verified | queues a tip into the tip UI queue (listing) |
| main+0xf6ae20 | 0xd503237f |  | verified | sets the close flag +0x104 when the shown tip id matches and removes queued entries of that id; the tip frame 0xf6b920 closes on +0x104 (listing) |
| main+0xf6d720 | 0xd503237f |  | verified | class 0x9 ctor (0x3b50 bytes, vtable 0x3338b48) (class table) |
| main+0xf982f8 | 0xd503237f |  | verified | class 0xb5 ctor (0xb8 bytes, vtable 0x3339a20): child of 66 elements (class table) |
| main+0xfba744 | 0xaa1303e0 |  | verified | 0xbd45c refused -> 0xfb8f58(menu, 1, 1) (listing) |
| main+0xfc6d30 | 0x36000180 |  | verified | with T set the pause menu chooses key guide set 19 or 171 (0xfc6d08..0xfc6d54) |
| main+0xfc7fe4 | 0x360001a0 |  | verified | T host routes Save and Quit to action 0xd (End GameShare, files kind 0xf via 0xfba620) (0xfc7fe4..0xfc8008) |
| main+0xfc8020 | 0x370005e0 |  | verified | menu action 0xe path entry; rejects the guest at 0xfc80dc (0xfc8020..0xfc80dc) |
| main+0x1031be4 | 0xd503237f | `Ui::CreateUiElement` +0x4 | verified | the pacibsp inside the UI factory (its entry 0x1031be0 starts with a test of x1); not a function entry (function-start table; callers call 0x1031be0) |
| main+0x1031c6c | 0x528006a8 | `Ui::CreateUiElement` +0x8c | verified | base of the factory's case addresses: case = 0x1031c6c + 4*entry of the u16 jump table at 0x283c740 (class table) |
| main+0x1032c64 | 0x528006a8 | `Ui::CreateUiElement` +0x1084 | verified | shared factory case for the classes that are the UI base as-is (class table) |
| main+0x1036f7c | 0xa941a2a9 | `Ui::CreateUiElement` +0x539c | verified | common exit of the UI factory: x22 = new element, x24 = class, x19 = element desc (runtime log of new classes) |
| main+0x1131570 | 0xd0011c88 |  | verified | worker job 0x11 of [0x3561730] (started via 0x75294 / 0x7583c): dispatches on mode s8 [0x34c3830] through switch table 0x2849573; writes result bool to 0x36cae10, clears busy 0x36cae0e (modes: 0 -> 0x1141f00(3), 1/2 -> (4), 3 -> (4, numeric), 4 -> (7, numeric), 5 -> (9, code max 16 min 5), 6 -> 0x1142190(buf,size,0), 7 -> 0x1142190(buf,size,1); buf/size from 0x36cae58/0x36cae60) |
| main+0x1f98aa4 | 0xd503237f |  | verified | quad builder run for every drawn quad each frame: s0/s1 half size, s2/s3 centre (traced live) |
| main+0x1f98b98 | 0x1e260049 | main+0x1f98aa4 +0xf4 | verified | point in the quad builder where size/centre values can be changed to move or mirror any pane (draw object at sp+0x58 picture / sp+0x60 window) (traced live) |


### Functions: Messages and talk

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Message::BuildMessageObject` | main+0xad640 | verified | read in the code; shown with 0xaa1324(layer, msg) |
| `Message::ShowMemberNameNotice` | main+0xd6960 | likely | call from the MemberDelete handler |
| `Talk::AddToStoryTalkSet` | main+0x11b0e0 | verified | listing |
| `Talk::UpdateHasStoryTalkSet` | main+0x11dbc0 | verified | listing |
| `Talk::StartTalk` | main+0x3180e0 | verified | callers 0x314054 (in 0x31347c, w3 set at 0x31404c) and 0x48fd9c (in 0x48fd50, w3 = 0 at 0x48fd94); only caller of 0x4c3ec8 with w4 = 0 |
| `Talk::QueueTalkLine` | main+0x339580 | verified | disassembly (kind store 3 at +0x664); 0x23fce0 checks the line first |
| `Talk::TalkComponentUpdate` | main+0x3ac440 | verified | disassembly |
| `Talk::GetOfferedSkit` | main+0x3ad37c | verified | listing |
| `Talk::SetStorySkit` | main+0x3ad540 | verified | listing |
| `Talk::TalkWalkUpTimerSet` | main+0x3afafc | verified | disassembly |
| `Talk::ScriptCond29` | main+0x3b09c4 | verified | disassembly |
| `Talk::RemoveTalkBalloons` | main+0x3b1800 | verified | completion use |
| `Talk::SetStorySkitByComponent` | main+0x3b2570 | verified | listing |
| `Talk::GetStoryStarterScene` | main+0x3b2814 | verified | listing |
| `Event::QueueGiveEvent` | main+0x3bcdc0 | verified | disassembly |
| `Message::MessageHelper` | main+0x44f820 | verified | read in the code |
| `Message::InitChoiceList` | main+0x451500 | likely | named as the init next to the filler |
| `Message::ClearChoiceList` | main+0x4518e0 | likely | named as the clear next to the filler |
| `Talk::QueuePlayerGivesItemEvent` | main+0x45f580 | verified | disassembly; record +0xe4 item, +0xe8 count, +0xec/+0xf0/+0xf4 item bits, +0xf8 w4, +0xfc w5, +0x100 w6, +0x104 byte, +0x108 from R+0x13e0990/2, +0x10c byte |
| `Talk::BuildTalkEndDelta` | main+0x480b60 | verified | listing 0x48143c..0x4815f8, 0x480e24..0x480ec8 |
| `Talk::TalkEventEndStep` | main+0x481e2c | verified | disassembly |
| `Event::EventCallback11_StartTalk` | main+0x48fd50 | verified | capstone 0x48fd50..0x48fda8; a slot can therefore hold several NPC keys |
| `Talk::TalkCallbackSlot26GiveSelected` | main+0x4908e0 | verified | call list |
| `Talk::GiftTakeCallbackSlot27` | main+0x49101c | verified | disassembly |
| `Talk::GiftReceiveCallbackSlot28` | main+0x491510 | verified | disassembly 0x491a38..0x491efc and 0x4915bc..0x49166c |
| `Talk::TalkCallbackSlot29Gift` | main+0x491f20 | verified | branches read; 0x492408 is slot 31 with the same shape (0x49267c) |
| `Talk::TalkCallback75BlockNearby` | main+0x498238 | verified | disassembly |
| `Talk::GiftReplyCallbackSlot119` | main+0x4a17fc | verified | disassembly 0x4a1a28..0x4a1b40; no daily gate in this slot |
| `Talk::RunPostTalkAction` | main+0x4b0b50 | likely | read |
| `Talk::EventSlot44GiveHeldItem` | main+0x4b7540 | verified | disassembly |
| `Talk::TalkSelectorTables` | main+0x4ba5c0 | verified | read |
| `Talk::TalkWalkUpProbe` | main+0x4be0a4 | likely | disassembly shape; lines unread |
| `Talk::StartTalkScript` | main+0x4bf7c0 | verified | disassembly |
| `Talk::TalkKindSelect` | main+0x4c024c | verified | capstone 0x4c0690..0x4c0710; writes the talk kind at req+2 (0x4c06f8 strh) |
| `Talk::TalkSelector_4c3ec8` | main+0x4c3ec8 | verified | disassembly |
| `Talk::TalkSelectorTable1093` | main+0x4c7260 | verified | read |
| `Talk::TalkCondition16_IsHost` | main+0x4cfb08 | verified | table entry and body |
| `Talk::TalkCondition19_NotOnline` | main+0x4cfe10 | verified | capstone |
| `Talk::TalkCondition1A` | main+0x4cfe40 | verified | static code reading |
| `Talk::TalkCondOnline` | main+0x4d04fc | verified | table bytes |
| `Talk::TalkCondNoParents` | main+0x4d0594 | verified | read |
| `Talk::TalkCond36IsVisitor` | main+0x4d0620 | verified | table entry is a branch to 0x376c4 |
| `Talk::TalkCondNotSpecial` | main+0x4d06b8 | verified | read |
| `Talk::TalkCondOwnUid` | main+0x4d3068 | verified | read |
| `Talk::TalkCondFlag10` | main+0x4d3120 | verified | read |
| `Talk::TalkCondition5F_DataSource` | main+0x4d4510 | verified | static code reading |
| `Talk::TalkCondition60_OfflineHouseCheck` | main+0x4d4844 | verified | capstone |
| `Talk::TalkCallback45BlockNearby` | main+0x4deb24 | verified | disassembly |
| `Talk::DisarmWalkUps` | main+0x4ec6c0 | verified | disassembly |
| `Message::MessageVtableMethod` | main+0x565e18 | verified | call graph |
| `Ui::ComfortLevelNotice` | main+0x988fe0 | verified | disassembly; text bank of 0xec not looked up |
| `Message::GetMainBankText` | main+0xa36e24 | verified | read statically |
| `Message::SetTextByRequest` | main+0xa801c0 | verified | read statically |
| `Message::RenderText` | main+0xa80700 | verified | read statically |
| `Message::WriteUtf8ToPane` | main+0xa81f80 | verified | read statically |
| `Message::LookupTagPicture` | main+0xa8332c | verified | called from the picture tag handler |
| `Message::ShowMessage` | main+0xaa1324 | verified | paired with BuildMessageObject |
| `Message::YesNoDialog` | main+0xaa1600 | guess | static reading only |
| `Message::ShowMessageWithChoices` | main+0xaa1c64 | verified | read in the code, callers pass a built message and choice list |
| `Message::IsChoiceAnswered` | main+0xaa1f44 | likely | read in the code |
| `Message::ReadChoiceIndex` | main+0xaa21cc | verified | calls read |
| `Message::IsChoiceWindowOpen` | main+0xaa2b04 | likely | read in the code |
| `Message::HandleTextTag` | main+0xe922dc | verified | read in the code; own tags verified in settings rows |
| `Message::HandlePictureTag` | main+0xe92780 | verified | read in the code |
| `Message::DrawTagPicture` | main+0xe93928 | likely | next step after the lookup |
| `Message::TextTagFormatDispatch` | main+0xe99c80 | likely | switch table plus handler strings |
| `Message::ExpandNameToken` | main+0xead130 | verified | 0xead1f0..0xead2b4 |
| `Message::SetTextById` | main+0xeba100 | verified | read statically |
| `Message::CopyBoundedString` | main+0x1122b50 | verified | called with 0x19 capacity by the name writers |
| `Message::MessageBaseCtor` | main+0x1af4118 | likely | callers |
| `Message::MessageAlloc` | main+0x1b7bc70 | likely | callers and callees |

### Globals: Messages and talk

| Name | At | Sure | Evidence |
|---|---|---|---|
| `TextTagFormatterTable` | main+0x3332040 | likely | switch table |
| `CommonValueVtable` | main+0x3350188 | verified | class table |
| `CommonArrayValueVtable` | main+0x3350208 | verified | class table |
| `CommonMapValueVtable` | main+0x3350318 | verified | class table |
| `GetDocumentRequestVtable` | main+0x33d6fb8 | verified | class table |
| `ListDocumentsRequestVtable` | main+0x33d7038 | verified | class table |
| `ListDocumentsResponseVtable` | main+0x33d70b8 | verified | class table |
| `WriteDocumentsRequestVtable` | main+0x33d7138 | verified | class table |
| `WriteDocumentsResponseVtable` | main+0x33d71b8 | verified | class table |
| `BeginTransactionRequestVtable` | main+0x33d7238 | verified | class table |
| `BeginTransactionResponseVtable` | main+0x33d72b8 | verified | class table |
| `CommitTransactionRequestVtable` | main+0x33d7338 | verified | class table |
| `CommitTransactionResponseVtable` | main+0x33d73b8 | verified | class table |
| `RollbackTransactionRequestVtable` | main+0x33d7438 | verified | class table |
| `KeepUserSessionRequestVtable` | main+0x33d74b8 | verified | class table |
| `KeepUserSessionResponseVtable` | main+0x33d7538 | verified | class table |
| `UpdateTargetRequestVtable` | main+0x33d75b8 | verified | class table |
| `DeleteTargetRequestVtable` | main+0x33d7638 | verified | class table |
| `SessionDocumentVtable` | main+0x33d76b8 | verified | class table |
| `DefermentVtable` | main+0x33d7738 | verified | class table |
| `TargetVtable` | main+0x33d77b8 | verified | class table |
| `WriteOperationVtable` | main+0x33d7838 | verified | class table |
| `UpdateResultVtable` | main+0x33d78b8 | verified | class table |
| `DeleteResultVtable` | main+0x33d7938 | verified | class table |
| `TransformResultVtable` | main+0x33d79b8 | verified | class table |
| `WriteResultVtable` | main+0x33d7a38 | verified | class table |
| `UpdateDocumentRequestVtable` | main+0x33d7ab8 | verified | class table |
| `MergeDocumentRequestVtable` | main+0x33d7b38 | verified | class table |
| `TransformDocumentRequestVtable` | main+0x33d7bb8 | verified | class table |
| `DeleteDocumentRequestVtable` | main+0x33d7c38 | verified | class table |
| `PreconditionVtable` | main+0x33d7cb8 | verified | class table |
| `FieldTransformVtable` | main+0x33d7d38 | verified | class table |
| `DefermentOperationVtable` | main+0x33d7db8 | verified | class table |
| `UpdateDefermentRequestVtable` | main+0x33d7e38 | verified | class table |
| `DeleteDefermentRequestVtable` | main+0x33d7eb8 | verified | class table |
| `DocumentsTargetVtable` | main+0x33d7f38 | verified | class table |
| `CollectionTargetVtable` | main+0x33d7fb8 | verified | class table |
| `DocumentChangeVtable` | main+0x33d8038 | verified | class table |
| `TargetChangeVtable` | main+0x33d80b8 | verified | class table |
| `StoryTalkMarkerObj` | main+0x3484660 | likely | read |
| `CurrentLanguagePtrSlot` | main+0x3484d58 | likely | name entry reads u32 at *[main+0x3484d58] |
| `TalkConditionTable` | main+0x34c2958 | verified | indexed call sites |
| `TalkConditionTable_34c2960` | main+0x34c2960 | verified | read via the entries' branch targets |
| `BusyNpcObject` | main+0x34efd40 | verified | 0x3180e0 entry check |
| `BeginTransactionResponseDefaultInstance` | main+0x3d092e8 | verified | class table |

### Fields: Messages and talk

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Save.talk_records` | +0x93ba0 (1 bytes) | verified | setter and getter |
| `Save.professor_skit_block` | +0x95bbe0 (32 bytes) | verified | setter |

### Hook sites: Messages and talk

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x248338 | 0xb9400008 |  | verified | (req {+0 u32 text type, +8 u8 id, +0x10 tag slots, +0x18 count, +0x20 capacity}) returns the text in the current language; used for the keyboard header (request layout read at 0x43d3f0..0x43d4e8) |
| main+0x285100 | 0xd503237f |  | likely | true when the creature has a parent link to this player (read) |
| main+0x2e7038 | 0x911c43ff |  | likely | item hand-over talk call (return 0x2e7038 <- 0x61e294) (log) |
| main+0x314054 | 0x94001023 | `Action::ActionPickup` +0xbd8 | verified | A-button interaction: calls 0x3180e0 with w3 = 1 (w3 set at 0x31404c); on success calls 0x1355ec (capstone) |
| main+0x31817c | 0x2a1f03e4 | `Talk::StartTalk` +0x9c | verified | the selector 0x4c3ec8 is called here with w4 = 0 (a real talk), w5 = 0 (capstone) |
| main+0x3181c8 | 0x94069d7e | `Talk::StartTalk` +0xe8 | verified | calls 0x4bf7c0(result, slot, req, w3 & 1) after the selector (capstone 0x318160..0x3181dc) |
| main+0x3181cc | 0x2a1f03e0 | `Talk::StartTalk` +0xec | verified | after 0x4bf7c0: w0 = its result (0 = nothing queued on some paths); sp+8 = request (kind +2, target actor id +6), w19 = slot, w22 = selector result (bit 0 = a talk was claimed) (capstone) |
| main+0x4c03e4 | 0x36000ac0 |  | likely | role row in the talk code: skips the visitor branch of table 960 row 35 (read) |
| main+0x4c0574 | 0x36000140 | `Talk::TalkKindSelect` +0x328 | verified | tbz w0 after the acquaintance test 0x332c80 (x22 = the creature's component, actor vt+0x410 + 0x2ca0, or stand-in main+0x3567db0); true -> return 0 (later stages), false -> 0x4c059c (disassembly; w0 read by this tbz alone) |
| main+0x4c0618 | 0xaa1703e0 |  | verified | inside 0x4c024c: 0x285100 (has parents) test, 'orn' at 0x4c0620 builds w23; no-parents creature takes the online IsHost split at 0x4c06d4; host path 0x4c06e0 (kind 3 or species talk table), visitor path 0x4c07e4 (kinds 10 / 11 = lines 0xa / 0xb) (disassembly) |
| main+0x4c06d4 | 0x97ef8e7a | `Talk::TalkKindSelect` +0x488 | verified | visitor gate in the talk handler: a member gets the stub talk (kind 10/11) here; result continues at 0x4c06d8 (static read of the gate and its two arms) |
| main+0x4d35f4 | 0x97ef42b2 | main+0x4d3368 +0x28c | verified | talk condition 81 of table 0x34c2960: false for any non-host online member outside shared island (role test in the condition body) |
| main+0xf2c3a0 | 0xf940042e |  | verified | (choices, {u16 ids, n}, a, b, flag): up to 6 entries of 0x358 bytes; entry +8 = 0x1c, +0x10 text id < 4000; count +0x1430, a/b +0x1438/+0x1434, flag +0x1442 (read in the code; init is 0x451500, clear 0x4518e0; a/b likely default/cancel) |
| main+0xf35f20 | 0xd503237f |  | likely | text formatter used to put a string argument into text 0xa8 (used with 0xa8 for the key-guide prompt) |
| main+0x1af7954 | 0xd503237f |  | likely | 0x34-byte tail-called helper run by about 100 static initializers at the start of text (one per message type) (callers; address is not a function entry in the image) |


### Functions: Events and the event queue

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Gimmick::IsPlayerInMinigame` | main+0x16918 | likely | tests read; meaning likely |
| `Event::ClearGlobalEventBusy` | main+0xba774 | verified | 0xba78c..0xba7d8 |
| `Online::IsBagRewardAllowed` | main+0xca194 | verified | call at 0x492498 re-read |
| `Event::IsBusPhaseNonZero` | main+0x117624 | verified | read in the static code reading code; state dispatch 0x475fb8 |
| `Event::SetSceneMarkedPlayed` | main+0x117650 | verified | byte scan; no reader found |
| `Player::GetOwnPlayerCell` | main+0x117838 | verified | read in the static code reading code; callers include quest cond 5 and box conditions |
| `Event::SetEventEndedFlag` | main+0x11d920 | verified | only caller is the runner end state; read in the static code reading code |
| `Event::CondLeaf410` | main+0x125f74 | verified | read in the static code reading code |
| `Event::CondLeafObjectUsed` | main+0x1263d4 | verified | read in the static code reading code |
| `Event::CondOwnerArea` | main+0x1280b4 | verified | read in the static code reading code |
| `Event::CondPlacedObjectNear` | main+0x128aa4 | verified | read in the static code reading code |
| `Event::CondBuildingBuildState` | main+0x129b40 | verified | read in the static code reading code; walks 16 records at Save+0xa316b0 |
| `Event::CondPlayerInBox` | main+0x129d14 | verified | read in the static code reading code; cell at sp+0x18, result tested at 0x129d54 |
| `Event::CondCharacterDistance` | main+0x129e90 | verified | read in the static code reading code |
| `Event::SkipConditionNode` | main+0x12a7fc | likely | first part read in the static code reading code |
| `Event::PlaySceneCommand` | main+0x12b544 | verified | read in the static code reading code and the interpreter case after it |
| `Event::FinishRecordScript` | main+0x1311d4 | verified | read in the static code reading code; called from 0x133cc0 |
| `Event::PostEndedIdNotice` | main+0x135720 | verified | read in the static code reading code |
| `Event::PostNotice3` | main+0x1357f0 | verified | read in the static code reading code |
| `Event::PostBuildingCompletedNotice` | main+0x136308 | verified | read in the static code reading code; only two callers, 0x85ec8c and 0x863d48 |
| `Talk::AddEventBalloon` | main+0x329440 | verified | read; replicates when w4 bit 0, online, GM+0x11 bit0 clear and IsHost |
| `Event::ConversationRowReaderA` | main+0x33ea40 | likely | scan |
| `Talk::AddSceneBalloon` | main+0x3a0180 | verified | read |
| `Event::ConversationRowReaderB` | main+0x3abbe0 | likely | scan |
| `Talk::AddReplicationBalloon` | main+0x3acca0 | likely | called by the balloon adders |
| `Talk::BalloonListAppend` | main+0x3b1380 | verified | read |
| `Talk::SortBalloonsA` | main+0x3b14e4 | guess | named with the adders |
| `Talk::SortBalloonsB` | main+0x3b15c0 | guess | named with the adders |
| `Talk::HasSomethingToSay` | main+0x3b1f78 | verified | read |
| `Talk::SetTimedStoryTalk` | main+0x3b2a44 | likely | static read |
| `Event::EventCmdPcLock` | main+0x43f2a4 | verified | scan of all events |
| `Event::EventCommandSkit` | main+0x44daa4 | verified | listing |
| `Event::SlotHasQueuedEvent` | main+0x459020 | verified | body read |
| `Event::QueueEvent` | main+0x45d5a0 | verified | every queue path calls it; range corrected from a later note |
| `Event::QueueEventWithCallback` | main+0x45dfe0 | likely | scan limits noted |
| `Event::StartEventByDataId` | main+0x460e60 | verified | read via 0x1ca554 |
| `Event::QueueItemGotEvent` | main+0x462844 | verified | static code reading; 0x9c1df8 calls it after a bag add when res+0xc == 0 (no recipe learned) |
| `Event::QueueItemGotEventFromStack` | main+0x4628e0 | verified | static code reading; callers 0x227398 0x227800 0x462844 0x4af234 0x4af6e0 0x5a3d40 0x7f9640 |
| `Event::QueueFollowupEvent` | main+0x465b60 | verified | static code reading |
| `Event::QueueSlotEvent` | main+0x4676c0 | verified | read |
| `Event::QueueTalkLineEvent` | main+0x467980 | verified | read |
| `Event::QueueEventOffer` | main+0x467ae0 | likely | read |
| `Event::QueuePartnerEvent` | main+0x4688c0 | verified | read in the code |
| `Event::WriteSoloPollResult` | main+0x46a788 | verified | callers read in the static code reading code |
| `Event::WritePollResultBlock` | main+0x46a890 | verified | read in the static code reading code (corrects an earlier +1/+2 order) |
| `Event::EventPickerA` | main+0x474b00 | verified | static read |
| `Event::EventRunnerState` | main+0x475fb8 | verified | cited from an earlier note |
| `Event::LoadEventScript` | main+0x476100 | verified | disassembly 0x476380.. |
| `Event::StartNextQueuedEvent` | main+0x479380 | verified | t3 listing |
| `Event::EventReadyTest` | main+0x479c60 | verified | HELD-EVENTS-RE as cited |
| `Event::IsEventPendingOrRunning` | main+0x47a140 | verified | static code reading |
| `Event::EventTrackStep` | main+0x47af20 | verified | read in the code |
| `Event::EventTrackStart` | main+0x47b0c0 | verified | read in the code |
| `Event::EventRunnerReset` | main+0x47b9c0 | verified | static code reading |
| `Event::EventChainEnd` | main+0x47bd00 | verified | only caller; equivalent mid point 0x47c9d8 (mov x0,x19, x19 = runner) |
| `Event::EventRunnerStartState` | main+0x47bf80 | verified | static code reading |
| `Event::EventRunnerRun` | main+0x47c320 | verified | read in the code |
| `Event::EventRunnerNextOrEnd` | main+0x47c820 | verified | capstone 0x47c9cc..0x47c9fc |
| `Event::EventCheckReferences` | main+0x47ddb4 | verified | read in the code |
| `Event::EventRunnerEndNotifyState` | main+0x47e140 | verified | static code reading; runs before the chain end so talk flags precede lock release |
| `Event::EventRunnerState5` | main+0x47e3e0 | verified | static code reading |
| `Event::EventCleanupState7` | main+0x47f360 | likely | named as a bit-1 setter |
| `Event::EventEndWalk` | main+0x480868 | verified | static code reading read |
| `Event::RunSceneEndActions` | main+0x481b40 | verified | static read of the table and callees; kinds 2/4/5/7 bodies not read |
| `Event::EventCondFlag8` | main+0x484814 | verified | scan of m_flags users |
| `Event::CbPlacedObjectTalkEnd` | main+0x48f628 | likely | callback body read by an assistant pass |
| `Event::CbCreatureLogRewardRow` | main+0x48fbc4 | likely | callback body read by an assistant pass |
| `Event::CbPlayerCounter5af9` | main+0x48fd10 | likely | callback body read by an assistant pass |
| `Event::CbTalkWithHeldItem` | main+0x48fdac | likely | callback body read by an assistant pass |
| `Event::CbGiveRewardGated` | main+0x492408 | verified | gate re-read by the lead |
| `Event::CbSwapItems` | main+0x49273c | likely | callback body read by an assistant pass; role tests 0xa40bc at 0x492a40, 0x376c4 at 0x492858/0x492a7c/0x492998 |
| `Event::CbCloseTalkUi` | main+0x4933c4 | likely | callback body read by an assistant pass |
| `Event::CbAbilityByVtable` | main+0x494bd4 | likely | callback body read by an assistant pass |
| `Event::CbRewardRowGrant` | main+0x494dc0 | verified | gate re-read by the lead (0x376c4 at 0x494e00) |
| `Event::CbStorySceneEnd` | main+0x4953e0 | likely | callback body read by an assistant pass |
| `Event::CbRelicAppraisalTalk` | main+0x496080 | likely | callback body read by an assistant pass |
| `Event::CbServiceJobStart` | main+0x4984a0 | likely | callback body read by an assistant pass |
| `Event::CbSceneMemoryTalk` | main+0x4995cc | likely | callback body read by an assistant pass |
| `Event::CbIslandTripPollResult` | main+0x49cc40 | likely | checked on cb/slot pairs |
| `Travel::TripVoteResultCallback` | main+0x49d040 | verified | seen in a run and read |
| `Event::CbIslandTrip` | main+0x49d468 | likely | callback body read by an assistant pass |
| `Event::CbIslandTripPollResultC` | main+0x49d7c0 | likely | callback body read by an assistant pass |
| `Event::CbIslandTripUndo` | main+0x49dbbc | likely | callback body read by an assistant pass |
| `Event::CbIslandLeaveStep1` | main+0x49dc80 | likely | callback body read by an assistant pass |
| `Event::CbIslandLeaveStep2` | main+0x49e41c | likely | callback body read by an assistant pass |
| `Event::CbIslandTripUndoB` | main+0x49e6cc | likely | callback body read by an assistant pass |
| `Event::CbBalloonRideTalkEnd` | main+0x49e960 | likely | callback body read by an assistant pass |
| `Event::CbTalkEndActorSearch` | main+0x49f0e0 | likely | callback body read by an assistant pass |
| `Event::CbLearnTwoRecipes` | main+0x4a1600 | likely | callback body read by an assistant pass |
| `Event::CbPickSceneByBusy` | main+0x4a2220 | likely | callback body read by an assistant pass |
| `Event::CbMinigameStepA` | main+0x4a2640 | likely | callback body read by an assistant pass |
| `Event::CbMinigameStepB` | main+0x4a2a28 | likely | callback body read by an assistant pass |
| `Event::CbMinigameRecordStep` | main+0x4a2d00 | likely | 54 instructions read, no follower call |
| `Event::CbMinigameResetSend` | main+0x4a2dd8 | likely | callback body read by an assistant pass |
| `Event::CbPickSceneByBusyB` | main+0x4a3080 | likely | callback body read by an assistant pass |
| `Event::OnBuildingBuilt` | main+0x4a3c10 | verified | only writer of the Center-built state; read in the static code reading code |
| `Event::PollResultCallback` | main+0x4a3f60 | verified | read in the static code reading code |
| `Event::SendSkitForceComplete2` | main+0x4a45e0 | verified | sender list |
| `Event::CbEndUseSomething` | main+0x4a75e0 | likely | callback body read by an assistant pass |
| `Event::CbGiveItem5CxN` | main+0x4a78c0 | likely | callback body read by an assistant pass |
| `Event::CbPickUpPlacedPart` | main+0x4a7b80 | likely | callback body read by an assistant pass; it gives, not takes |
| `Event::CbStoreCreatureSpecies` | main+0x4a8020 | likely | callback body read by an assistant pass |
| `Event::CbItemHandOverVars` | main+0x4a8800 | likely | callback body read by an assistant pass |
| `Event::CbItemRewardScene` | main+0x4a8ce0 | likely | callback body read by an assistant pass |
| `Event::CbStoreCompanionId` | main+0x4a95a4 | likely | callback body read by an assistant pass |
| `Event::CbSaveLookBytes` | main+0x4aa944 | likely | callback body read by an assistant pass |
| `Travel::VotePromptCallback` | main+0x4ab5fc | verified | read from a static code reading listing; jump table 0x4ab6c4 |
| `Event::CbWorldObjectEvent` | main+0x4ac040 | likely | callback body read by an assistant pass |
| `Event::EventTripSlot180` | main+0x4ac680 | likely | slot table row |
| `Event::EventTripToCloudIsland` | main+0x4aca80 | verified | slot table row and request fills |
| `Event::EventTripSlot182` | main+0x4acb14 | likely | slot table row |
| `Event::CbRelicAppraisalHeld` | main+0x4ad9e0 | likely | callback body read by an assistant pass |
| `Event::CbCampaignHistory` | main+0x4aedd8 | likely | callback body read by an assistant pass |
| `Event::CbTeachRecipe2f9` | main+0x4af2e0 | likely | callback body read by an assistant pass |
| `Event::CbTeachRecipeVar` | main+0x4af68c | likely | callback body read by an assistant pass |
| `Event::CbSetDeltaFlagByRecord` | main+0x4af77c | likely | callback body read by an assistant pass |
| `Event::CbTalkHeldItemObject` | main+0x4afa24 | likely | callback body read by an assistant pass |
| `Event::TripEventStep` | main+0x4b1b34 | verified | 0x4b1b50..0x4b1cb4 |
| `Event::SceneEndQueueEvent` | main+0x4b23a0 | verified | read in static code reading code |
| `Event::SceneEndQueueMessage` | main+0x4b24f0 | likely | read via pseudocode tool; args partly lost |
| `Event::SceneEndResetPartnerAi` | main+0x4b2560 | verified | read in the code |
| `Event::SceneEndQueueNearChara` | main+0x4b29c0 | likely | first 120 pseudo lines read |
| `Event::SceneEndPartnerScene` | main+0x4b2ca8 | verified | read in the code |
| `Talk::TalkSelector` | main+0x4c1220 | likely | named in the adders list |
| `Event::EventPickerB` | main+0x4d3820 | verified | static read |
| `Event::EventPickerC` | main+0x4d3bc4 | verified | static read |
| `Event::ClearTalkArmedEventManager` | main+0x4edf60 | verified | data-flow pass |
| `Travel::StartPoll` | main+0x539408 | verified | read; failure path observed |
| `Event::HandleSkitPlay` | main+0x55c0b8 | verified | listing |
| `Event::HandleSkitForceComplete` | main+0x55c398 | verified | handler listing |
| `Event::ReceivePollState` | main+0x57ecf0 | verified | body read |
| `Event::AreaPollOpenCheck` | main+0x580a98 | verified | body read, host and member logs |
| `Event::PollBusyTest` | main+0x5815bc | verified | body read |
| `Event::HasValidName` | main+0x581da0 | verified | body read |
| `Event::ResetPoll` | main+0x582264 | verified | body read |
| `Event::TargetIdToPlayer` | main+0x8e1650 | verified | data-side enum with four players per group |
| `Event::ConversationRowReaderC` | main+0x955f20 | likely | scan |
| `Travel::RequestIslandTrip` | main+0x9a50ac | likely | named in the trip notes |

### Globals: Events and the event queue

| Name | At | Sure | Evidence |
|---|---|---|---|
| `EventQueuePtr` | main+0x3483eb0 | verified | dereferenced at the call of 0x45d5a0 |
| `TalkStatePtrSlot` | main+0x34842a0 | likely | readers found by the slot address |
| `EventCallbackTable` | main+0x3484e08 | likely | record +0x660 is set from entry [22] |
| `EventScriptCallbackTable` | main+0x34c2038 | verified | table read; callbacks called only through the table |
| `EventCallbackTable_34c20a0` | main+0x34c20a0 | verified | slot reads in 0x45f580 / 0x3bcdc0 / 0x339580 |
| `SceneEndActionTable` | main+0x34c2728 | verified | table read from the image; 0x481b40 dispatches through it |
| `TalkMenuAndPostTalkTable` | main+0x34c2770 | likely | base arithmetic |
| `PostTalkActionTable` | main+0x34c2818 | likely | base arithmetic |
| `TalkCallbackTable` | main+0x34c3060 | verified | callee join on the predicate |
| `EventRunnerArray` | main+0x35650f8 | verified | static code reading fields and writers |

### Fields: Events and the event queue

| Name | At | Sure | Evidence |
|---|---|---|---|
| `ContentRecord.header` | +0x0 (80 bytes) | verified | matcher and 0x130cc4 reads |
| `ContentScheduler.active_count` | +0x0 (4 bytes) | verified | read in the tick and arm code |
| `ContentScheduler.entries` | +0x180 (9672 bytes) | verified | entry layout from the arm tail and the tick |
| `ContentScheduler.script_handles` | +0x6a5a8 (8 bytes) | verified | 0x132758 releases and re-requests it |
| `ContentScheduler.record_pool` | +0x6cb38 (80 bytes) | likely | filled by 0x131da0 |
| `ContentScheduler.polled_list_0` | +0x786b8 (16904 bytes) | verified | read in the pollers and 0x134e2c |
| `ContentScheduler.talked_list` | +0x88ed8 (16904 bytes) | verified | placement by lowest set trigger bit |
| `ContentScheduler.building_done_list` | +0xdb778 (16904 bytes) | verified | read in the notifier |
| `ContentScheduler.notice_payload` | +0x11aaa0 (2 bytes) | verified | leaf reads |
| `ContentScheduler.notice_kind` | +0x11aae0 (4 bytes) | verified | leaf code and 0x136308 write |
| `EventRunner.state` | +0xc (4 bytes) | verified | setup and state-0 code |
| `EventRunner.poll_results` | +0x1f68 (5 bytes) | verified | copy function 0x46a890 |
| `EventRunnerSlot.state_now` | +0x8 (4 bytes) | verified | read in the setup and start functions |
| `EventRunnerSlot.state_next` | +0xc (4 bytes) | verified | read in the setup and start functions |
| `EventRunnerSlot.event_id` | +0x10 (2 bytes) | verified | read in the setup and start functions |
| `EventRunnerSlot.scene` | +0x1468 (2 bytes) | verified | read in the setup and start functions |
| `EventRunnerSlot.subject_actor` | +0x1a86 (2 bytes) | verified | read in the setup and start functions |
| `EventRunnerSlot.actor_ids` | +0x1a88 (16 bytes) | verified | read in the setup and start functions |
| `EventRunnerSlot.actor_count` | +0x1a90 (2 bytes) | verified | read in the setup and start functions |
| `EventRunnerSlot.hold_count` | +0x1ab0 (4 bytes) | likely | read in the setup and start functions |
| `EventRunnerSlot.ownership_wait` | +0x1b10 (1 bytes) | verified | read in the setup and start functions |
| `EventRunnerSlot.slot_byte` | +0x2000 (1 bytes) | verified | read in the setup and start functions |
| `GameMgr.notice_gate_object` | +0x98 (8 bytes) | likely | loaded in 0xb530c with cbz |
| `GameMgr.event_bus` | +0xd0 (8 bytes) | verified | all literal writers searched in the static code reading |
| `GameMgr.event_queue_ptr` | +0x3bb620 (8 bytes) | likely | 0xb0d74, 0x548dd4 |
| `Save.played_scene_bits` | +0x4a2cec (500 bytes) | verified | byte scan of all functions; written at scene end |
| `Save.m_flags_word` | +0x6cfdd8 (4 bytes) | verified | scene-end write; read only by condition 0x484814 |
| `Save.crosstalk_rows_seen` | +0x73b2f8 (301 bytes) | verified | writers and readers listed in the event-end notes |
| `Save.skit_history_counter` | +0x73ce62 (32 bytes) | verified | written at scene end; no reader found |

### Hook sites: Events and the event queue

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x10c170 | 0x0a280168 | `Story::StepActionAbility` +0xa0 | verified | bit clear (bic) of the event command that sets or clears an ability (instruction) |
| main+0x11cdec | 0x2a0003e8 | `Quest::QuestConditionDispatch` +0x134 | verified | return of the quest condition 5 box test: result moved from w0 into w8; false takes the refusal path (read in the static code reading code; word 0x2a0003e8) |
| main+0x129d54 | 0x36000540 | `Event::CondPlayerInBox` +0x40 | verified | return of the 0xbb8 cell test: tbz w0 jumps to the epilogue when false; bounds are in w24,w23,w21 / w25,w22,w20 (read in the static code reading code; word 0x36000540) |
| main+0x12fa20 | 0xaa1403f3 |  | verified | return address of the interpreter's call of the play-scene command from a record's run (read in the static code reading code) |
| main+0x1ca554 | 0xd503237f |  | verified | (x0, slot w1, w2, w3): calls 0x460e60(w3, w1) (0x1bed78 lookup -> data id -> table rows -> the event); callers: A press 0x31347c at 0x3142c8, and Link Play message type 0x27 handler 0x55a39c (visitor only) (call graph read) |
| main+0x1cc5d8 | 0x71004c3f |  | verified | check in the A-press branch 0x314284 (target +0x674); census row 1cc614: host raises game event 0xd for the slot, a member raises none (read) |
| main+0x2400e0 | 0x12003c29 |  | likely | queues an event (e.g. 0x1296, 4015) without a callback (read in the creature log branch and the dream-trip departure) |
| main+0x240270 | 0x911c43ff |  | verified | generic event-offer wrapper entry used by the vote prompt and the staying-event offer (seen as 'by=generic') |
| main+0x2946d0 | 0xb0019688 |  | verified | (slot) -> the slot's runner; its u32 +0x10 is set whatever the runner state (so a grant wait counts as 'plays an event') (read in the static code reading code) |
| main+0x2a2a3c | 0xd503237f |  | likely | refreshes the local friend balloon of 0x2a2b64 (named in the notes) |
| main+0x2a2b64 | 0xd503237f |  | likely | adds a local kind-2 balloon (scene 0xf00) from the friend record; refreshed by 0x2a2a3c; conditions read AIState +0x19/+0x38/+0x3b/+0x3c/+0x41 and R+0x6cfddc bit 5 (read) |
| main+0x2e6ce0 | 0xd503237f |  | verified | (slot 0, scene, &local player id, -1, ..., flag 1): queues a scene through 0x45d5a0 (called by the play-scene command 0x12b544) |
| main+0x3b1f9c | 0xd503237f | `Talk::HasSomethingToSay` +0x24 | verified | story-skit part of 'has something to say': skit 0x3ad37c in 1..0xbb7 or story gates (read) |
| main+0x47720c | 0x360004a0 | `Event::LoadEventScript` +0x110c | verified | return of bl IsHost at 0x477208 (tbz w0,#0 -> visitor branch 0x4772a0 which asks and pushes +0x1b10); true goes to the own-index test (word 0x360004a0 read) |
| main+0x477264 | 0x36001340 | `Event::LoadEventScript` +0x1164 | verified | return of bl IsHost at 0x477260: false -> 0x4774cc takes vt+0x470(actor,&own) with NO owner test (unconditional take); true -> owner compare (word 0x36001340 read) |
| main+0x4774e8 | 0x3600013c | `Event::LoadEventScript` +0x13e8 | verified | tbz on the all-actors-ready flag w28: true sets +0xc=0 when +0x1b10 is set (wait for grants) else +0xc=1; false aborts at 0x47750c (read in the static code reading code; word 0x3600013c) |
| main+0x47750c | 0x79750e68 | `Event::LoadEventScript` +0x140c | verified | event start abort path: subject +0x1a86 not ready -> shows the busy text 0xf1, calls runner callback, params +2 \|= 0x4000, +0xc=6 (read in the static code reading code (reached by tbz w28 at 0x4774e8)) |
| main+0x47bfe4 | 0x0a000318 | `Event::EventRunnerStartState` +0x64 | verified | and w24,w24,w0 in runner state 0: the IsMine join, reached only after the visitor branch of 0x476100 pushed +0x1b10 (read; unreachable on the host branch) |
| main+0x47c030 | 0x36000098 | `Event::EventRunnerStartState` +0xb0 | verified | tbz on the all-actors-IsMine flag w24: true -> state 1, false -> runner callback and abort to state 6 (read in the static code reading code; word 0x36000098) |
| main+0x47c9d8 | 0xaa1303e0 | `Event::EventRunnerNextOrEnd` +0x1b8 | verified | mov x0, x19 just before the chain-end call (x19 = runner) (listing) |
| main+0x47c9dc | 0x97fffcc9 | `Event::EventRunnerNextOrEnd` +0x1bc | verified | the only call site of the chain end 0x47bd00 (callers) |
| main+0x482218 | 0x37000080 | `Talk::TalkEventEndStep` +0x3ec | verified | tbnz w0,#0 after bl IsHost (0x482214): host / offline arm -> 0x482228 (0x286de4 then 0x3a89fc gain); non-host first needs 0x28538c(comp) (word 0x37000080; w0 read by this tbnz alone; no shared island test before it) |
| main+0x48fda0 | 0xa9417bfd | `Event::EventCallback11_StartTalk` +0x50 | verified | return address of the chained 0x3180e0 call in 3708's callback 11 (seen as the 'from' of the chained talk) |
| main+0x49ccfc | 0x794002a8 |  | likely | site where a dream-trip callback reads the talker's go byte (read) |
| main+0x49d274 | 0x794002a8 | `Travel::TripVoteResultCallback` +0x234 | likely | site where the dream-trip callback reads the talker's go byte (halfword load) (read) |
| main+0x49d3f0 | 0x17ffff93 | `Travel::TripVoteResultCallback` +0x3b0 | verified | offer of event 4018 (staying) from the dream-trip callback 0x49d040 (callback 0x59) (seen as the 'by' of the 4018 offer) |
| main+0x49d894 | 0x79400288 |  | likely | site where a dream-trip callback reads the talker's go byte (read) |
| main+0x4a1adc | 0x2a0802d8 | `Talk::GiftReplyCallbackSlot119` +0x2e0 | likely | instruction in the exchange reply before the decline test (an orr of two registers) (disassembly word) |
| main+0x4a1b70 | 0x52000008 | `Talk::GiftReplyCallbackSlot119` +0x374 | verified | eor right after the 0xa40bc host test at 0x4a1b6c in the exchange reply: an online non-host is declined here (disassembly; word is an eor immediate) |
| main+0x4abc50 | 0x140000f5 | `Travel::VotePromptCallback` +0x654 | verified | generic offer site: prompt callback of event 4220 offers event 4015 here (return address seen) (seen as the 'by' of the 4015 offer) |
| main+0x4acb4c | 0xd503237f | `Event::EventTripSlot182` +0x38 | likely | continuation of the slot 182 stage trip (slot 182 target chain) |
| main+0x4c01f0 | 0x17fffe59 |  | likely | call of 0x3180e0 chain into generic talk event 3682 (named as the source of event 3682) |


### Functions: Event scripts

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Script::SchedulerReset` | main+0xb0bc0 | verified | static code reading |
| `Script::ContentsTick` | main+0xb50a0 | verified | callers of pollers/run step/loader all resolve to this one function |
| `Script::OrderMoverA` | main+0x11690c | likely | call graph |
| `Script::ContentsBusyGate` | main+0x1186ec | likely | callee of 0x131200 and 0x129e90 |
| `Script::ActionTimeZone` | main+0x1231f0 | likely | call-graph edges from the action dispatcher |
| `Script::ContentsEvalLeaf` | main+0x12483c | verified | leaf table read, all 101 kinds classified |
| `Script::CondGimmickUsedMode` | main+0x126344 | verified | static code reading |
| `Contents::CondContentRecordRan` | main+0x1266a0 | verified | read in the code |
| `Contents::ContentRecordAccess` | main+0x126868 | likely | read in the code |
| `Contents::CondContentTimer` | main+0x1268f0 | verified | read in the code |
| `Contents::CondContentVar` | main+0x126b10 | verified | read in the code |
| `Contents::CondContentVarVar` | main+0x126c54 | verified | read in the code |
| `Script::EvalCondB63` | main+0x128e64 | verified | read |
| `Script::CondCharaNearPoint` | main+0x12a418 | verified | static read: row *(**(main+0x3483b58)+0xc0)+point*0x20, 0x168234 gives the cell, 0x121690 tests the box |
| `Contents::ActPlaceChara` | main+0x12aca0 | verified | read in the code |
| `Script::ActionWarpCell` | main+0x12af00 | verified | listing 0x12af00..0x12b104 read |
| `Script::ActionWarpPoint` | main+0x12b108 | verified | static code reading lines 47-70 read |
| `Script::ActionOrder4b1` | main+0x12b29c | likely | call graph depth 5 |
| `Script::ActionSetStoryTalk` | main+0x12b634 | verified | static code reading read; called from 0x130990 inside the interpreter |
| `Script::ActionTimedStoryTalk` | main+0x12b780 | likely | static read |
| `Script::ContentActionTip` | main+0x12b904 | verified | listing |
| `Script::ContentActionHudGuide` | main+0x12b94c | verified | static code reading read |
| `Script::SetGlobalEventBusy` | main+0x12ba1c | verified | only direct set found; clear is in 0xba774 |
| `Contents::ActEffectFlags866` | main+0x12bab4 | verified | read in the code |
| `Script::ScriptFastForwardTime` | main+0x12bc64 | verified | case of the script interpreter 0x12f690; quest effect 0x1223a4 does the same with u16 args +2/+4/+6 |
| `Script::ActionContentFlag` | main+0x12be94 | likely | action word layout: +4 entry index (times 0x25c8), +8 index n |
| `Script::ActionContentTimer` | main+0x12bfb8 | likely | named as timer writers |
| `Script::ActionContentTimerB` | main+0x12c074 | likely | named as timer writer |
| `Script::ActionContentTimerC` | main+0x12c12c | likely | named as timer writer |
| `Script::ActionContentVarAdd` | main+0x12c1e4 | likely | words +4 entry index, +8 var index |
| `Script::ActionContentVarSet` | main+0x12c2a4 | likely | words +4 entry index, +8 var index |
| `Script::ActionStoryFlagSet` | main+0x12c46c | likely | named as credit site in the leaf table |
| `Script::ActionHintGroupSet` | main+0x12c600 | verified | writer read |
| `Script::ActionOrderDb4` | main+0x12c98c | likely | call graph depth 5 |
| `Script::ActionOrderDb7` | main+0x12caf4 | likely | call graph depth 5 |
| `Script::ActionWalkToPoint` | main+0x12cb40 | verified | interpreter case read in the static code reading |
| `Script::ActionOrderDc4` | main+0x12cb70 | likely | call graph depth 5 |
| `Script::ActionOrderDc6` | main+0x12cba0 | likely | call graph depth 5 |
| `Script::ActionOrderDca` | main+0x12cd54 | likely | call graph depth 5 |
| `Script::ActionOrderDcd` | main+0x12cd88 | likely | call graph depth 5 |
| `Script::ActionOrderDd0` | main+0x12cdc4 | verified | call graph depth 5 |
| `Script::ActionOrderDd4` | main+0x12ce90 | likely | call graph depth 5 |
| `Script::ActionFollowAttachDf2` | main+0x12d060 | likely | call graph depth 5 |
| `Script::ActionOrderDf6` | main+0x12d558 | likely | call graph depth 5 |
| `Script::ActionOrderE02` | main+0x12d6dc | likely | call graph depth 5 |
| `Script::ActionPush` | main+0x12dbb8 | verified | static code reading lines read |
| `Script::ScriptCommandSetHome` | main+0x12dd60 | verified | read the static code reading; interpreter 0x12f690 |
| `Script::ActionLotReward` | main+0x12ded0 | likely | direct call edges |
| `Script::ActionSetBlock` | main+0x12e38c | likely | direct call edges; whether each fires is unread |
| `Script::ContentsActionInterpreter` | main+0x12f690 | verified | no contents action tests the visitor bit; whose write it is = the trigger of the running record |
| `Contents::SkipActionHelper` | main+0x1309a4 | likely | named in a note |
| `Script::BuildContentTriggerMask` | main+0x130cc4 | verified | whole function read; other writers of +0x30 not searched |
| `Script::ContentsRunRecord` | main+0x131200 | verified | byte scan: single bl caller; callees 0x1186ec, 0x12483c, 0x12f690; no nesting of runs |
| `Script::ContentsEntryLoad` | main+0x131b40 | verified | call graph |
| `Script::ContentsEntryInsertSorted` | main+0x132940 | verified | static code reading 920..983 |
| `Script::ContentsResumeRecord` | main+0x132a40 | verified | read in the static code reading; caller chain 0x131da0 <- 0x131b40 <- 0xb50a0 / 0xb3940 |
| `Script::ContentsRecordListInsert` | main+0x132dc0 | verified | static code reading read |
| `Script::ContentsRecordUnlink` | main+0x132f00 | verified | static code reading read |
| `Script::ContentsMatchRecord` | main+0x133020 | verified | callee list read |
| `Script::ContentsRunQueueFlush` | main+0x134580 | verified | static code reading read |
| `Script::ContentsEntryFree` | main+0x134740 | verified | static code reading read |
| `Script::ContentsPollHigh` | main+0x134880 | verified | only caller 0xb50a0 (tick step 3) |
| `Script::ContentsPollMid` | main+0x134980 | verified | only caller 0xb50a0 |
| `Script::ContentsPollRest` | main+0x134a80 | verified | only caller 0xb50a0 |
| `Script::ContentsRunStep` | main+0x134b80 | verified | call graph + byte scan of callers; ring walk read at 0x134bcc..0x134be4 |
| `Contents::AddRecordToTriggerLists` | main+0x134e2c | verified | read in the code |
| `Script::ContentsRunQueueInsert` | main+0x1350c0 | verified | whole-image byte scan finds exactly 6 direct callers and no pointer to it; body read in the static code reading; ordering by record +8 (script id) |
| `Script::ContentsNotify` | main+0x1353a0 | verified | 39 call sites enumerated; no direct path to 0x131200 or 0x134b80; refused insert unlinks the record |
| `Contents::NotifySceneEnded` | main+0x1356b8 | verified | read in the code; called by runner end state 0x47e140 |
| `Contents::NotifyUniqueRequestStep` | main+0x135788 | verified | read in the code; callers 0x48f45c, 0x4b0b70, 0x61aa80, 0x61abdc |
| `Contents::NotifyKind4` | main+0x135874 | verified | read in the code; no event condition found for kind 4 |
| `Script::PostNoticePlaceBlock` | main+0x1358dc | verified | poster table row |
| `Contents::NotifyObjectPlaced` | main+0x13596c | verified | read in the code; both callers act on a player actor |
| `Script::PostNoticeKind6` | main+0x135a18 | verified | poster table row |
| `Contents::NotifyBlockBroken` | main+0x135a84 | verified | read in the code; callers 0x9c0810, 0x9c1590, 0x42b188 |
| `Script::PostNoticeObjectBreak` | main+0x135b00 | verified | poster table row |
| `Contents::NotifyItemGot` | main+0x135b7c | verified | read in the code; the quiet add 0x2e4970 never fires it |
| `Script::PostNoticeKind11` | main+0x135bec | verified | poster table row |
| `Script::NotifyGimmickTouch` | main+0x135c5c | verified | static code reading |
| `Script::NotifyGimmickUsedMode` | main+0x135cf4 | verified | static code reading |
| `Script::NotifyGimmickUsed` | main+0x135d80 | verified | static code reading |
| `Script::PostNoticeKind15` | main+0x135e00 | verified | poster table row |
| `Script::PostNoticeKind18` | main+0x135e6c | verified | poster table row |
| `Script::PostNoticeMoveHitsCreature` | main+0x135ed8 | verified | poster table row; counter counted down by tick 0xb50a0 |
| `Script::PostNoticeMoveHitsObject` | main+0x135fe8 | verified | poster table row |
| `Script::PostNoticeMoveHitsBlock` | main+0x13606c | verified | poster table row |
| `Script::PostNoticeMoveBreak` | main+0x1360f0 | verified | poster table row |
| `Contents::NotifyKind8` | main+0x136174 | verified | read in the code |
| `Script::PostNoticeKind20` | main+0x1361c4 | verified | poster table row |
| `Script::PostNoticeKind21` | main+0x136230 | verified | poster table row |
| `Script::PostNoticeKind22` | main+0x13629c | verified | poster table row |
| `Script::PostNoticeKind25` | main+0x136370 | verified | poster table row |
| `Script::PostNoticeKind26` | main+0x1363dc | verified | poster table row |
| `Contents::NotifyInputMode` | main+0x1364a4 | verified | read in the code |
| `Script::PostNoticeKind30` | main+0x13664c | verified | poster table row; already reaches the host via event 0x1e |
| `Script::OrderPointMover` | main+0x137320 | likely | call graph |
| `Script::PostNoticeKind31` | main+0x13a2b8 | verified | poster table row |
| `Talk::TalkListQueryCond31` | main+0x3b0ba8 | verified | whole function read |
| `Script::CmdWaitFrames` | main+0x430fc4 | verified | read in static code reading code |
| `Script::ScriptCmd01_RunGetter` | main+0x43108c | verified | listing read |
| `Script::CmdTalkLine` | main+0x431940 | verified | callees read in the static code reading code |
| `Script::CmdTipPopup` | main+0x43253c | verified | caller scan; returns 0x432718 and 0x43276c |
| `Script::CmdActorMotion` | main+0x433880 | verified | read in the static code reading code |
| `Script::TalkCmdFade` | main+0x435c04 | verified | seen in a run |
| `Script::ScriptCmd44_PlayerNameEntry` | main+0x43d3e0 | verified | static code reading and static code reading; reached only through the command table 0x34c1230; x0/x1 never read; dispatcher 0x44f6e8 re-runs it while it returns 1 |
| `Script::CmdCallBuildingVirtual` | main+0x43e7d8 | verified | listing |
| `Script::CmdSpawnAndWait` | main+0x444180 | verified | read in the code |
| `Script::ScriptCmd76_TownNameEntry` | main+0x4447c0 | verified | static code reading read |
| `Script::CmdMovePlayer` | main+0x444a48 | verified | function table lookup and listing |
| `Script::StartPoll` | main+0x444dac | verified | body read; polarity likely |
| `Script::ScriptCommand122` | main+0x444fd8 | verified | script_commands table |
| `Script::CmdWaitPoll` | main+0x445a0c | verified | read in the code |
| `Script::ScriptCmd130` | main+0x445fa0 | verified | table slot and call |
| `Script::ScriptCmd131` | main+0x446fe4 | verified | calls listed |
| `Script::CmdOpenBuilding` | main+0x447dec | verified | read in the code |
| `Script::CmdBuildingState` | main+0x44a724 | verified | read in the code |
| `Script::ScriptCommand165` | main+0x44b8e8 | verified | script_commands table |
| `Script::CmdBalloonCreatureCall` | main+0x44e1c0 | verified | capstone 0x44e3c0..0x44e4ec |
| `Script::RunScriptCommand` | main+0x44f6e8 | verified | listing; all 209 entries have a distinct handler |
| `Script::ScriptCmdDoesNotWait` | main+0x44f7ec | verified | id list read |
| `Script::ScriptGetter0F_NameReaction` | main+0x4846b4 | verified | listing 0x43108c, table entry 0x34c1930; the script likely picks a text line from group table 2351 ids 23..27 |
| `Script::CallbackSlot174SetFriendFlag` | main+0x4aae54 | verified | listing 0x4ab0f0..0x4ab248 |
| `Script::CallbackSlot175SetFriendFlag` | main+0x4ab268 | verified | listing 0x4ab324..0x4ab3c0 |
| `Script::ScriptCallback195SetTalkArmed` | main+0x4ae68c | verified | pseudocode read whole |
| `Contents::EffectDataEntrySet` | main+0x5fa434 | verified | read in the code |
| `Player::PostGimmickUse` | main+0x765b54 | verified | static code reading and static code reading |
| `Message::MessageWindowPreStepCheck` | main+0xaa2454 | likely | dispatcher listing |
| `Message::MessageWindowSettle` | main+0xaa2604 | likely | dispatcher listing |
| `Message::MessageWindowPreStepA` | main+0xaa2bdc | likely | dispatcher listing 0x44f71c..0x44f790 |
| `Script::MoveWithCharacterController` | main+0x2621740 | verified | binding read in the code |
| `Script::MoveAndJumpWithCharacterController` | main+0x2621988 | verified | binding read in the code; CC calls (vf20 sweep with 7, vf28 set, vf78 commit) likely |

### Globals: Event scripts

| Name | At | Sure | Evidence |
|---|---|---|---|
| `ScriptCommandTable` | main+0x34c1230 | verified | named in the script layout decode |
| `ScriptSubCommandTable` | main+0x34c18b8 | likely | call shape; count likely |
| `ScriptCallbackPointerTable` | main+0x34c1998 | likely | address search found 0x4851dc only here |
| `ScriptArgResolverTable` | main+0x34c1c58 | likely | table walked; purpose likely |
| `InvalidActorHandleU16` | main+0x34d1c68 | likely | address used by 0x12b5dc..0x12b610; meaning from other notes |

### Fields: Event scripts

| Name | At | Sure | Evidence |
|---|---|---|---|
| `ContentsMgr.gimmick_b` | +0x11aad4 (2 bytes) | verified | notifier bodies read in the static code reading |
| `ContentsMgr.gimmick_a` | +0x11aad6 (2 bytes) | verified | notifier bodies read in the static code reading |
| `ContentsMgr.gimmick_mode` | +0x11aad8 (1 bytes) | verified | notifier bodies read in the static code reading |
| `ContentsMgr.notice_kind` | +0x11aae0 (4 bytes) | verified | notifier bodies read in the static code reading |
| `Save.content_records_player` | +0x6a54f0 (6720 bytes) | verified | record accessors 0x126868, 0x1268f0, 0x126b10, 0x126c54 |
| `Save.content_records_stage` | +0x9659a0 (53760 bytes) | verified | record accessors; re-arm loop in 0xb2d20 |
| `ScriptCommand.args` | +0x8 (8 bytes) | verified | 0x444dac |
| `ScriptContext.work` | +0x38 (8 bytes) | verified | handler ctx reads |
| `ScriptContext.command_state` | +0x54 (4 bytes) | verified | dispatcher listing |
| `ScriptWork.building_key` | +0x15dc (12 bytes) | verified | command 0x4e listing |
| `ScriptWork.player_id` | +0x1a86 (2 bytes) | verified | command 0x78 listing |
| `ScriptWork.window_player` | +0x2000 (1 bytes) | likely | dispatcher pre-step reads |

### Hook sites: Event scripts

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x11a544 | 0xd503237f |  | verified | walk-to-point worker (id w0, point w1, arg w2, dir w3, mode w4==1): id 1..0x3ff, point 1..0x7ff; position = cell*100 - 102400 + 0.5; direction wrapped +-180; calls 0x117d44 (static code reading read; address is inside the function) |
| main+0x124aa4 | 0x52813888 | `Script::ContentsEvalLeaf` +0x268 | verified | condition leaf 0x9c4: {kind, negate, u32 request id, u32 state}; refuses an id byte outside 1..200 and a state outside 1..5 (static code reading) |
| main+0x1257cc | 0xbd400e80 | `Script::ContentsEvalLeaf` +0xf90 | verified | condition 0xc80: calls 0x1106f0(data id, r) (read) |
| main+0x1257dc | 0x97ffabc5 | main+0x1257cc +0x10 | verified | bl 0x1106f0 inside contents condition 0xc80 (creature near player); return 0x1257e0 (xref list) |
| main+0x125b74 | 0xb9000288 | `Script::ContentsEvalLeaf` +0x1338 | likely | condition 0x4b0: true when GM+0xd8+0x11aad0 u32 +0x10 == 0xa and u16 +0 == item arg (local player placing/holding that item state) (read) |
| main+0x129f54 | 0x97ff99e7 | `Event::CondCharacterDistance` +0xc4 | verified | bl 0x1106f0 inside contents condition 0xc81 (same plus busy gate); return 0x129f58 (xref list) |
| main+0x12a4fc | 0xa9434ff4 | `Script::CondCharaNearPoint` +0xe4 | verified | return of the 0xd52 evaluator: result in [x19], data id in x20 (static read) |
| main+0x12ff54 | 0xb8010688 | `Script::ContentsActionInterpreter` +0x8c4 | verified | action 0xbcc stride: the code steps 4 words (str w8,[x20],#0x10) though some data files hold 3-word 0xbcc actions (disassembly vs file words) |
| main+0x130990 | 0xaa1403f3 | `Script::ContentsActionInterpreter` +0x1300 | verified | call of the 0x7da handler 0x12b634 inside the interpreter (static code reading read) |
| main+0x130994 | 0xaa1303e0 | `Script::ContentsActionInterpreter` +0x1304 | verified | default case of the contents action switch: returns the same pointer, so unknown ids no-op (the caller then advances the index anyway) (disassembly; caller 0x131200 stores the pointer and increments the index at 0x131298..0x1312a4) |
| main+0x132b9c | 0x94000949 | `Script::ContentsResumeRecord` +0x15c | verified | bl 0x1350c0 in the resume/list insert (return 0x132ba0) (byte scan) |
| main+0x134918 | 0x940001ea | `Script::ContentsPollHigh` +0x98 | verified | bl 0x1350c0 in poller 0x134880 (return 0x13491c) (byte scan) |
| main+0x134a18 | 0x940001aa | `Script::ContentsPollMid` +0x98 | verified | bl 0x1350c0 in poller 0x134980 (return 0x134a1c) (byte scan) |
| main+0x134b18 | 0x9400016a | `Script::ContentsPollRest` +0x98 | verified | bl 0x1350c0 in poller 0x134a80 (return 0x134b1c) (byte scan) |
| main+0x134be8 | 0x360002c0 | `Script::ContentsRunStep` +0x68 | verified | instruction right after the only call of 0x131200 (tbz w0,#0); every return of the record run passes it (the only call site of the record run is at 0x134be4; this is its return point) |
| main+0x13552c | 0x52800038 | `Script::ContentsNotify` +0x18c | verified | first match-loop call of 0x1350c0 inside the notifier (return 0x13552c-area) (byte scan of bl to 0x1350c0) |
| main+0x13559c | 0x37000240 | `Script::ContentsNotify` +0x1fc | verified | second match-loop call of 0x1350c0 inside the notifier (byte scan) |
| main+0x168234 | 0xf9400408 |  | verified | (row+8, arg, &x, &y, &z, &flag) -> w0 != 0 and the block cell of a point row (used by the 0xd52 evaluator) |
| main+0x17d6b4 | 0xd503237f |  | verified | inline kind 9 notice (object, position, object kind 0x1dd); the whole body returns on a visitor; callers 0x17ccbc, 0x1f1600 (read in the code) |
| main+0x1f21b8 | 0xd503237f |  | verified | second inline poster of kind 9; ret 0x1f25fc (poster table row) |
| main+0x1f97d0 | 0xd503237f |  | verified | inline kind 35 notice with time period 1..7 (+0x11aaec); callers include clock 0x1f79b8 (read in the code) |
| main+0x1f9f60 | 0xd503237f |  | verified | clock new-day body with the kind 17 notice; whole body returns on a visitor; called from 0x1f79b8 (read in the code) |
| main+0x3b0b8c | 0x940f3849 | `Talk::ScriptCond29` +0x1c8 | verified | condition 29 visitor refusal (flag set, visitor and not Cloud -> 0); Cloud visitor gets true when the record's +0x10 flag is set (whole-function read of 3b09c4) |
| main+0x3b0d70 | 0x940f37d0 | `Talk::TalkListQueryCond31` +0x1c8 | verified | condition 31 visitor refusal (then mask bit 4 0xbb808 and GM+0x18 != 5); same Cloud exception as condition 29 (read in 3b0ba8) |
| main+0x435d6c | 0xf9401e68 | `Script::TalkCmdFade` +0x168 | verified | fade-out call site inside talk command 0x1b (seen as 'from' of the fade) |
| main+0x43d4fc | 0x52800020 | `Script::ScriptCmd44_PlayerNameEntry` +0x11c | verified | the cancelled/empty return path (returns 1) (listing) |
| main+0x43d584 | 0x90018928 | `Script::ScriptCmd44_PlayerNameEntry` +0x1a4 | verified | after the name stores: x20 = language, Save+0x74187c + lang*0x20 holds the new name (stores read @0x43d514..0x43d5f4) |
| main+0x44f7b8 | 0xd63f0100 | `Script::RunScriptCommand` +0xd0 | verified | the indexed call through the script command table at 0x34c1230 (listing) |
| main+0x4ae7e8 | 0x940b4132 | `Script::ScriptCallback195SetTalkArmed` +0x15c | verified | bl IsCloudIslandStage inside callback 195 gating the dirty mark after the off-Cloud store (return site 0x4ae7ec); 0x4ae804 gates the delta bit 40 (read in the callback pseudocode) |
| main+0x4d35cc | 0x940aadb9 | main+0x4d3368 +0x264 | likely | talk condition 81: Cloud does not refuse a non-host online player; Palette-type town and story refuse (town-vs-story site table) |
| main+0x4d6544 | 0x39406108 |  | likely | talk condition 126: Cloud visitor gets a house comparison that story/town visitors are refused; needs Cloud NPC records R+0xadcdf8 (town-vs-story site table) |


### Functions: Quests, requests and story

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Quest::StageStartRerunEffects` | main+0xb4b60 | verified | questfx rows 523 B1/B2 and 234 B0 match the charas it tests (0xa9 = 169, 0x79 = 121); unlocks QL+0x210 before the calls |
| `Stage::HasMaskBit18` | main+0xbb92c | verified | gate of the habitat-count step |
| `Story::StartStoryLine` | main+0x10aaa8 | verified | read in the static code reading code |
| `Story::ListStoryNodesAtStep` | main+0x10ade0 | verified | REA static code reading read |
| `Story::StoryResetStepBits` | main+0x10b1a0 | verified | body read |
| `Quest::EventBusTriggerMatch` | main+0x10b960 | verified | static code reading |
| `Story::StoryBusGate` | main+0x10bc94 | verified | body read |
| `Story::StepActionAbility` | main+0x10c0d0 | verified | read in the code |
| `Story::StepActionAbilityByTier` | main+0x10c33c | verified | read in the static code reading code and the tier id bytes in the image (66 67 68 69) |
| `Story::StoryBusSceneEnded` | main+0x10d260 | verified | body read |
| `Story::QuestClosedTrigger` | main+0x10d3a0 | verified | calls 0x1135c0, 0x113740, 0x10b960, 0x10db38, 0x10dca0 |
| `Story::StoryQueuePrerequisites` | main+0x10d7c0 | likely | call graph |
| `Story::IsStorySafeMoment` | main+0x10f0c8 | verified | listing |
| `Player::PlayerAreaBoxCheck` | main+0x1133f4 | likely | listing |
| `Story::GetStoryLevel` | main+0x1135c0 | verified | read in the code |
| `Resident::CanBindUniqueRequest` | main+0x11435c | verified | listing and static code reading agree |
| `Ability::IsAbility92AndNoFlag2` | main+0x1145ac | verified | read |
| `Story::GetStageStateBit` | main+0x114c1c | verified | callers include the PC object methods; writers are 0x12e1d0 and 0x44a724 |
| `Quest::CheckQuestPrereqRowB` | main+0x114cbc | verified | read in the code |
| `Quest::GetQuestPrerequisite` | main+0x114e40 | verified | read in the code |
| `Quest::CheckQuestPrereqRow` | main+0x115168 | verified | read in the code; feature it serves not identified |
| `Quest::FlagRequestWaitQuests` | main+0x11598c | verified | read in the code; called by the mission list builder 0xfaa240 |
| `Quest::PlaceNpcActor` | main+0x1182d8 | verified | effect handlers read |
| `Story::MarkStoryMissionUiForScene` | main+0x1188c0 | verified | body read; strb scan: only 0x118be0 and this write the state |
| `Quest::MissionRowReached` | main+0x118b04 | verified | read in the static code reading code |
| `Quest::SetStoryQuestUiStateOnClose` | main+0x118be0 | verified | static code reading |
| `Quest::InitQuestList` | main+0x118d44 | verified | only writer of the global; cleared by 0x119010 |
| `Quest::TeardownQuestList` | main+0x119010 | verified | writer of the global |
| `Quest::ClearQuestLists` | main+0x11933c | verified | static code reading |
| `Quest::RebuildQuestListsForStage` | main+0x119640 | verified | call list read; gate: GM != 0, GM+0x8c bit0, 0x538750() == 0, not (GM+0x98 != 0 and PM+0x30 vt+0x148); does NOT itself call 0x119920/0x119f60 (the stage start 0xb2920 does) |
| `Quest::CheckQuestConditions` | main+0x119920 | verified | read the static code reading; called from 0xba71c and 0xb2b68; DLC ids also gated by 0x3561790 and 0x11d338 |
| `Quest::QuestListCStep` | main+0x119f60 | verified | static code reading |
| `Quest::GrantAbilitiesAtStageStart` | main+0x11a100 | verified | listed among the seven writers |
| `Quest::RepostCompletedQuestRequests` | main+0x11a2c0 | verified | capstone 0x11a2c0..0x11a540 |
| `Quest::GrantAbilitiesOfClosedQuest` | main+0x11a800 | verified | map built from table 949 +0 by 0xa45c70; read by 0xa58c00 |
| `Quest::QuestRequestOfId` | main+0x11a920 | verified | listing |
| `Quest::GetQuestRow` | main+0x11ac38 | verified | read in the code; stage byte read from the row |
| `Quest::ArePrerequisitesDone` | main+0x11af60 | verified | read in the code |
| `Quest::QuestEffectSwitch` | main+0x11b214 | verified | table bytes vs branch targets |
| `Quest::QuestPump` | main+0x11b600 | verified | static code reading; never reads the state for A |
| `Quest::RemoveFromUShortList` | main+0x11b800 | likely | call shape |
| `Quest::QuestRowStartKind` | main+0x11b938 | verified | read by the C step |
| `Quest::StartQuest` | main+0x11bc60 | verified | static code reading |
| `Quest::CompleteQuest` | main+0x11bd3c | verified | read the static code reading |
| `Quest::RemoveFromListA` | main+0x11be60 | likely | call shape |
| `Quest::SetQuestStateAndClose` | main+0x11bf9c | verified | callers: the pump B step and effect 0x15; read in the static code reading code |
| `Quest::RunQuestEffectSet` | main+0x11c0a4 | verified | read in the static code reading code |
| `Quest::UnlockFollowUpQuests` | main+0x11c220 | verified | static code reading (earlier note said list A: wrong) |
| `Quest::CancelQuestContent` | main+0x11c3a0 | verified | read in the static code reading code; safe with no armed entry |
| `Contents::ArmContent` | main+0x11c4a0 | verified | static code reading; callers 0x11bd3c, 0x11a2c0, 0xb2d20 |
| `Contents::CancelContent` | main+0x11ca60 | verified | static code reading |
| `Quest::RemoveFromListD` | main+0x11cb80 | likely | call shape |
| `Quest::QuestConditionDispatch` | main+0x11ccb8 | verified | jump table bytes and disassembly |
| `Quest::QuestGoalFromEvent` | main+0x11d4a0 | verified | callers 0x11d920, 0x11da64, 0x11dae0, 0x11db5c |
| `Quest::MatchEventArgs` | main+0x11d748 | verified | read in the code |
| `Quest::RaiseEventType0xd` | main+0x11da64 | verified | read in the code; caller body not read |
| `Quest::RaiseEventType0x12` | main+0x11dae0 | verified | read in the code; caller body not read |
| `Quest::RaiseEventType0x1c` | main+0x11db5c | verified | read in the code; caller body not read |
| `Quest::ReadQuestCondition` | main+0x11e1bc | verified | read in the code |
| `Quest::ReadEffectCommand` | main+0x11e520 | verified | readers' bodies and the id ranges read |
| `Quest::DlcQuestSlot` | main+0x11e884 | verified | read in the code |
| `Quest::ReadQuestCondition_11e89c` | main+0x11e89c | verified | reader and table 1206 rows compared |
| `Quest::GetQuestEffectSet` | main+0x11f064 | verified | read in the code |
| `Quest::QuestEffectSetAbilities` | main+0x121bb8 | verified | effect switch table maps types 1 and 0x3a here |
| `Quest::Effect05_OpenCreatureGroup` | main+0x1221a0 | verified | handler read; read by the wild spawn picker 0x1c2c60 |
| `Quest::Effect08_Weather` | main+0x12230c | verified | handler read |
| `Quest::QuestEffectFastForwardClock` | main+0x1223a4 | verified | disassembly |
| `Quest::Effect0B_NpcMove` | main+0x122450 | verified | handler read |
| `Quest::Effect0C_NpcWanderBox` | main+0x122470 | verified | handler read; record Save+0x779028+chara*0x40 |
| `Quest::EffectCreateNpcStub` | main+0x122544 | verified | bytes and capstone |
| `Quest::EffectRemoveActor` | main+0x12255c | verified | read in an earlier pass |
| `Quest::Effect10_NpcActionTownBit` | main+0x1225bc | verified | handler read |
| `Quest::QuestEffectCloseOther` | main+0x1226c0 | verified | read; depth-1 reach of 0x11bf9c |
| `Quest::Effect18_TerrainSphere` | main+0x1227b4 | verified | handler read |
| `Quest::Effect19_SetOneAbility` | main+0x1227fc | verified | handler read |
| `Quest::Effect1B_SpecialtyWorkFlag` | main+0x1228f8 | verified | handler read |
| `Quest::Effect1D_WeatherType` | main+0x122a14 | verified | handler read |
| `Quest::Effect20_RebuildGlowList` | main+0x122a48 | verified | handler read |
| `Quest::Effect22_StageTwoAdvance` | main+0x122a8c | verified | handler read |
| `Quest::Effect23_GiveRewardSet` | main+0x122af0 | verified | no quest row uses type 0x23 |
| `Quest::QuestEffectTownRegister` | main+0x122c08 | verified | read the static code reading; only caller is the dispatcher |
| `Quest::Effect28_NpcMoveExtra` | main+0x122d30 | verified | handler read |
| `Quest::Effect2B_NpcCommandC` | main+0x122d58 | verified | handler read |
| `Quest::QuestEffectType2E` | main+0x122e90 | verified | switch table entry for 0x2e |
| `Quest::QuestEffectTownRecordBit5` | main+0x122edc | verified | switch table entry for 0x2f |
| `Quest::Effect32_AiSkipReactionTrans` | main+0x122fd0 | verified | handler read |
| `Quest::Effect33_EventPopWild` | main+0x123008 | verified | handler read |
| `Quest::Effect34_NpcMoveVariant` | main+0x123028 | verified | handler read |
| `Quest::Effect35_PlaceNpcAtBlock` | main+0x123054 | verified | handler read |
| `Quest::EffectResetChara` | main+0x123384 | verified | read in an earlier pass; 1a is mov w0,#0x2c then this |
| `Quest::Effect25_SendNpcHome` | main+0x123d80 | verified | handler read |
| `Quest::QuestEffectSetHome` | main+0x1245c0 | verified | call chain read in the static code reading |
| `Quest::CondFriendPointCompare` | main+0x127580 | verified | disassembly; jump bytes at 0x2806293 |
| `Ability::ScriptAbilitySetClear` | main+0x12c35c | verified | read in the static code reading code; leaf entry (first word is a load of [x0+4], no frame setup); ids 0x95/0x96 additionally refresh the map |
| `Contents::ActQuestOpenBC0` | main+0x12c4cc | verified | read in the code |
| `Quest::ActionSetUniqueRequestFlag` | main+0x12c528 | verified | static code reading code read |
| `Contents::ResetContentSlot` | main+0x1319c0 | verified | called by 0x11ca60 for active entries with status < 3 |
| `Contents::SetupContent` | main+0x131da0 | verified | static code reading; node kinds not read |
| `Contents::AdvanceContentTimers` | main+0x132420 | verified | static code reading |
| `Contents::RequestContentResource` | main+0x132758 | verified | static code reading |
| `Quest::ContentsTalkedToCharacter` | main+0x1355ec | verified | capstone 0x314054..0x314070 |
| `Event::PostFeedNotice` | main+0x136548 | verified | disassembly; first word pacibsp |
| `Quest::ReportFeedProgress` | main+0x33503c | verified | disassembly 0x3353c0..0x335414 |
| `Quest::RequestOfCreatureIndex` | main+0x3b2190 | likely | call shape in 0x119640 |
| `Resident::GetGeneralEntry` | main+0x3b74d0 | likely | read in the code |
| `Quest::Effect11_CharaRecordByte` | main+0x3b8574 | verified | handler read; same record GameReplication kind 0xb carries |
| `Quest::QuestEffectSkill` | main+0x3bcca8 | verified | call-graph path |
| `Quest::ShowSkillLearnedNotice` | main+0x45eae0 | likely | call from the type-0x02 case |
| `Story::StoryOffTest` | main+0x538750 | guess | named in 0x10bc94 |
| `Resident::AddChallengeProgress` | main+0x54fd60 | verified | read in the code |
| `Challenge::RecordChallengeClaim` | main+0x550080 | verified | whole function read |
| `Story::ApplyAreaLevel` | main+0x57f1ac | verified | read in the static code reading code; level copy chosen by role (Cloud byte, visitor mirror, or own) |
| `Challenge::SetParticipant` | main+0x5be220 | verified | whole function read |
| `Challenge::SetParticipantEntry` | main+0x5be520 | likely | first 40 lines read |
| `Challenge::FindParticipantIndex` | main+0x5be910 | verified | whole function read |
| `Quest::Effect1E_MemoryPiece` | main+0x5d1264 | verified | handler write read |
| `Quest::GetQuestState` | main+0x5d85c0 | verified | read in the code; 19 callers |
| `Quest::SetStoryQuestState` | main+0x5d865c | verified | all bl sites to it listed: 0x11bcbc, 0x11bda4, 0x11c008 |
| `Quest::GetQuestFlag` | main+0x5d86e4 | verified | read in the code; readers 0x119920, 0x119f60, pump |
| `Quest::SetQuestFlag` | main+0x5d8774 | verified | both entries share the same first instruction (id - 1 index) |
| `Quest::UniqueRequestTick` | main+0x6125c0 | verified | listing of 0x62dddc |
| `Resident::UniqueRequestStateLists` | main+0x612ae0 | verified | read in the code |
| `Resident::UniqueRequestOffer` | main+0x612f50 | likely | named in the request notes |
| `Resident::UniqueRequestOfferStep` | main+0x6132b8 | verified | read in the code |
| `Quest::UniqueRequestState3Checker` | main+0x613c9c | verified | static code reading code read |
| `Resident::UniqueRequestFulfilStep` | main+0x6145e4 | verified | read in the code |
| `Resident::UniqueRequestTakeOn` | main+0x614860 | verified | read in the code |
| `Resident::QueueRequestSlot` | main+0x6154c0 | verified | read in the code |
| `Resident::UniqueRequestTownMatch` | main+0x615b90 | verified | read in the code |
| `Quest::GetHabitatGroupCount` | main+0x6166d8 | verified | static code reading code read |
| `Quest::UniqueRequestComplete` | main+0x618304 | verified | listing |
| `Resident::CountHandInRequestsGoal` | main+0x618b00 | verified | read in the code |
| `Quest::CompletionReward` | main+0x618dd0 | verified | w21 = w2 passed at 0x618598 |
| `Resident::OfferNextUnique` | main+0x619508 | verified | read in the code |
| `Resident::UniqueProgressCount` | main+0x619c00 | verified | stores read |
| `Resident::UniqueRequestTalkStep` | main+0x61aa80 | verified | read in the code |
| `Resident::BindUniqueRequests` | main+0x61ccc0 | verified | read in the code |
| `Quest::UniqueRequestWaitingLine` | main+0x61dad8 | verified | static code reading code (code listing) read |
| `Quest::GeneralRequestTick` | main+0x61f220 | verified | listing; called from 0x62dddc at 0x62de5c |
| `Resident::GeneralCheck34` | main+0x61f800 | verified | read in the code |
| `Resident::GeneralMirrorReader` | main+0x62096c | verified | read in the code |
| `Resident::GeneralRequestOffer` | main+0x620bd4 | verified | read in the code |
| `Quest::GeneralRequestComplete` | main+0x6218e0 | verified | listing |
| `Quest::IsGeneralRequestUpkeepCandidate` | main+0x6234c0 | verified | listing |
| `Quest::ClearType9RequestEntry` | main+0x6253c4 | verified | listings |
| `Quest::SetRequestDayLimit` | main+0x628344 | verified | listings 0x6212d8..0x621318, 0x628344, 0x6282c0 |
| `Resident::SetGeneralRequestState` | main+0x628ec0 | verified | read in the code |
| `Quest::AddGeneralProgress` | main+0x6292b8 | verified | listing |
| `Quest::RaiseGeneralRequestKind6` | main+0x6294c0 | verified | listing |
| `Quest::RequestAcceptHandIn` | main+0x62a1a0 | verified | listing |
| `Quest::GeneralProgressHabitat` | main+0x62b3e0 | verified | listing; visitor test at entry |
| `Quest::GeneralProgressType9` | main+0x62b72c | verified | visitor return read |
| `Quest::GeneralProgressType2E` | main+0x62bbc0 | verified | tbnz after the visitor getter at 0x62bbf4 |
| `Quest::GeneralProgressCreatureGiven` | main+0x62be5c | verified | listing |
| `Quest::InitGeneralRequestsForActor` | main+0x62c0a0 | verified | called right after 0x61ccc0 from 0x295600 |
| `Quest::RequestManagerFrame` | main+0x62dddc | verified | listing |
| `Quest::ReportHabitatRequestProgress` | main+0x62de60 | verified | call list |
| `Resident::HostApplyGeneralStep` | main+0x62e0a4 | verified | read in the code |
| `Resident::WipeGeneralMirror` | main+0x62e160 | verified | read in the code |
| `Challenge::ClearChallengeTables` | main+0x62f460 | verified | asm head |
| `Resident::ChallengeFrame` | main+0x631020 | verified | read in the code |
| `Resident::ChallengeDrain` | main+0x6319e0 | verified | read in the code |
| `Resident::ChallengeApply` | main+0x6333e0 | likely | main path read; tail not read |
| `Challenge::WriteGoalUpdate` | main+0x633f60 | verified | asm 0x633f84..0x634a28 |
| `Quest::GetChallengeBaselineIndex` | main+0x634ec4 | verified | used in the baseline pick |
| `Challenge::ReadGoalUpdate` | main+0x6355c0 | verified | slot loop and state branches read in full |
| `Challenge::ReadProgressBaseline` | main+0x636c34 | verified | whole function |
| `Challenge::IsChallengeParticipant` | main+0x636ddc | likely | first arm read |
| `Quest::OpenChallenge` | main+0x637040 | likely | role-census verify notes |
| `Challenge::ChallengeReopenTest` | main+0x6371b0 | guess | first 70 lines |
| `Quest::WriteChallengeState` | main+0x63732c | likely | role-census verify notes |
| `Money::PayChallengeReward` | main+0x637480 | verified | 0x637500..0x637534 |
| `Challenge::ClaimChallenge` | main+0x639440 | verified | asm 0x639440..0x639504 |
| `Challenge::SendChallengeClaim` | main+0x63a940 | likely | claim path |
| `Quest::RunHabitatChallengeStep` | main+0x63ec80 | verified | procedure callers lookup |
| `Quest::StepHabitatCountChallenges` | main+0x63efa0 | verified | whole function read; holds the baseline pick at 0x63f428 |
| `Quest::BuyItemsChallengeHandler` | main+0x6438c0 | verified | hand read of the skip; request case from the role census |
| `Resident::ClaimChallengeGoal` | main+0x645c90 | verified | read in the code |
| `Challenge::BuildClaimableList` | main+0x645f20 | verified | asm |
| `Challenge::BuildClaimedByOthersList` | main+0x646520 | verified | asm |
| `Quest::Effect29_UniqueRequestFlag` | main+0x65486c | verified | handler read |
| `Creature::RegisterPlacedHabitat` | main+0x957630 | verified | listing |
| `Creature::HabitatDetectionRecord` | main+0x95820c | verified | listing 0x95820c..0x9585e8 |
| `Creature::ApplyReplicatedHabitat` | main+0x959d00 | verified | listing and call list |
| `Quest::QuestCloseGlowMarker` | main+0x9832e0 | likely | static code reading |
| `Creature::HabitatScanTick` | main+0x9aa160 | verified | listings |
| `Creature::PlacedHabitatRecordStep` | main+0x9b1ebc | verified | listing |
| `Challenge::ClaimWhatOthersClaimed` | main+0xe55d40 | likely | asm and call list |
| `Quest::PlayReportKind` | main+0x1136580 | likely | called with those kinds by effects 0x1e, 0x03, 0x02 |
| `Quest::PlayReportFunctionFlag` | main+0x1137158 | verified | static code reading; 0x1227fc passes the command id, 0x121bb8 each id it sets (an earlier note said no argument: wrong) |

### Globals: Quests, requests and story

| Name | At | Sure | Evidence |
|---|---|---|---|
| `QuestEffectSwitchTable` | main+0x2805c68 | verified | table bytes compared with the switch targets |
| `QuestConditionJumpTable` | main+0x2805ca8 | verified | table bytes read from the image |
| `StoryStepActionTable` | main+0x322d658 | verified | table read in the image and the static code reading code |
| `QuestListPtr` | main+0x34efd60 | likely | refs list: readers 0x115580 0x115994 0x1226e4 0x1fba54 0x2f9898 0x3ad75c 0x3ad818 0x3b26a0 0x3b27ec 0x47e1e0 0x7d5068 0x86a700 |
| `RequestMgr` | main+0x3565160 | verified | handlers take M6 = MU+0x32d8; walk in 0x62b3e0 |
| `ChallengeMgr` | main+0x3565170 | verified | habitat-count step and shop reads |

### Fields: Quests, requests and story

| Name | At | Sure | Evidence |
|---|---|---|---|
| `GameMgr.contents_scheduler` | +0xd8 (8 bytes) | verified | loads at 0x31406c and 0x47e1bc |
| `GameMgr.quest_lists` | +0x3b9328 (560 bytes) | verified | rebuild 0x11933c/0x119640 and pump read in the static code reading code |
| `Save.ability_bits` | +0x4a26a8 (32 bytes) | verified | written by the ability set command and step actions 2 and 8; copied into the member record by 0x535240 |
| `Save.story_ctrl_flag` | +0x4a26c8 (4 bytes) | verified | serializer reads one byte each at x20+40..43 |
| `Save.story_stage_flags` | +0x4a26cc (8 bytes) | verified | readers 0xb12a0, 0xb1aec, 0x49f40; writers 0x10bdc8 (bit 0), 0x10c4d8 (bit 1), quest effects |
| `Save.story_stage_state` | +0x4a2bcc (256 bytes) | verified | serializer through the same 8-byte helper as the stage flags; writers 0x12e1d0 and 0x44a724 |
| `Save.quest_state_words` | +0x4a3700 (2000 bytes) | verified | flag on quest 2 in state 3 turned 0x4a3704 from 3 to 0x103 to 4 in a live run |
| `Save.quest_dlc_history` | +0x4a3f00 (512 bytes) | verified | getter 0x5d85c0 maps DLC ids; 0x11e884 returns id-0x20 |
| `Save.quest_ui_state` | +0x4a4100 (256 bytes) | verified | both writers build this base and write 5/3 at row-1 <= 199 |
| `Save.trainer_level` | +0x4a4400 (1 bytes) | verified | step action 5 builds this offset; condition 0x1283dc reads it |
| `Save.story_line_entry` | +0x4a4410 (16 bytes) | verified | serializer names m_StoryId/m_StoryCounter/m_StoryConditionFlags at +8/+0xa/+0xc |
| `Save.quest_open_history` | +0x6faa09 (1 bytes) | verified | effect 04 inline write |
| `Save.unique_request_records` | +0x6fabd9 (800 bytes) | verified | condition types 1 and 0x13 read it; request notes |
| `Save.challenge_state` | +0x6fb0ae (216 bytes) | verified | claim path 0x645c90 |
| `Save.memory_piece_history` | +0x73a552 (1 bytes) | verified | 0x5d1264 |
| `Save.area_max_level` | +0x7414b4 (32 bytes) | likely | named in the 3b notes |
| `Save.effect_command_flags` | +0x972ba8 (8 bytes) | verified | read by 0x1145ac |
| `Save.cloud_challenge_progress` | +0xf9757c (259416 bytes) | verified | 0x5af540 and 0x5bdfe0 twins |
| `Save.cloud_challenge_progress_v67` | +0xfd6ad4 (1032 bytes) | verified | baseline pick 0x63f428 |

### Hook sites: Quests, requests and story

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0xb2b84 | 0xf9406a60 | `Stage::StageStart` +0x264 | verified | return of the 0x11a2c0 content arm call in the stage start (only caller of 0x11a2c0) |
| main+0xba728 | 0x370001e0 | `Story::Update` +0xc8 | verified | tbnz on the busy test result (0x1186ec(0) at 0xba724): a set bit skips the pump and the +0x688 step for the frame (read in the static code reading code and the instruction word 0x370001e0) |
| main+0x110488 | 0x9400009a | main+0x110448 +0x40 | verified | bl 0x1106f0 in the story tip step 0x110448: checks the local player's own bag counts; return 0x11048c (step read in full 0x110448..0x110548) |
| main+0x11354c | 0xd001a268 | `Player::PlayerAreaBoxCheck` +0x158 | likely | box check queue call for scene 270 (listing) |
| main+0x11b5a0 | 0xd65f03c0 |  | verified | the dispatcher's return label for out-of-range types and for type 0x12 (no case) (b.hi target and the empty 0x12 slot both land here) |
| main+0x11b79c | 0x94000242 | `Quest::QuestPump` +0x19c | verified | quest pump: runs the closing quest's set A (0x11c0a4 which = 1), just before the state close at 0x11b7a8 (call edges) |
| main+0x11b7a8 | 0x940001fd | `Quest::QuestPump` +0x1a8 | verified | quest pump: calls the close step 0x11bf9c(1, id, 4) (call edge 0x11bf9c <- 0x11b7a8) |
| main+0x11b7b4 | 0x9400029b | `Quest::QuestPump` +0x1b4 | verified | pump B step: the only call of UnlockFollowUps (0x11c220) with the quest list in x19 (read in the code) |
| main+0x11bcbc | 0x9412f268 | `Quest::StartQuest` +0x5c | verified | state setter call 0x5d865c(S, id, 2) (callers of the setter) |
| main+0x11bda4 | 0x9412f22e | `Quest::CompleteQuest` +0x68 | verified | state setter call 0x5d865c(S, id, 3) (callers of the setter) |
| main+0x11c008 | 0x9412f195 | `Quest::SetQuestStateAndClose` +0x6c | verified | state setter call 0x5d865c(S, id, 4) inside the close step (callers of the setter) |
| main+0x11c00c | 0xf94002e8 | `Quest::SetQuestStateAndClose` +0x70 | verified | return point of the state setter 0x5d865c(id, 4) inside the quest close step (p0re notes) |
| main+0x122130 | 0x79400401 | `Quest::QuestEffectSwitch` +0x6f1c | verified | type 0x03 PERSONAL case: learn recipe id +2 (1..0x5da) through 0x2e7240, quiet when +4 == 0, +6 != 0 flag (handler read; sets recipe history bit1 and counts) |
| main+0x122668 | 0x79400401 |  | verified | type 0x13 WORLD case: m_sKairikiFlag (Save+0x972cf4): id +2 (<0xfff), bools +6, +8; +4 == 0 clears (handler read) |
| main+0x122740 | 0xd503237f | `Quest::QuestEffectCloseOther` +0x80 | verified | after the state-1 check, calls the quest state setter 0x11bf9c(1, id, 4) (return at 0x122730) (call edge 0x11bf9c <- 0x122730) |
| main+0x122784 | 0xb0019b08 |  | verified | type 0x17 WORLD case: m_sTimezoneLight (+0x158) = hour +2 (<0x18) when +4 != 0 else 0xffff (handler read) |
| main+0x122898 | 0x0a280168 | `Quest::Effect19_SetOneAbility` +0x9c | verified | bit clear (bic) of the ability set/clear effect (instruction) |
| main+0x122938 | 0xd503237f |  | verified | type 0x1c WORLD case: m_sSpecialtyWorkFlagVer2 (+0x164, 5 slots x 8 B): +2 != 0 sets the slot for chara +6 (bool +4, u8 +8, u8 +0xa, bool +0xc) else clears (handler read) |
| main+0x122bd0 | 0xd503237f |  | verified | type 0x24 WORLD case: chara +2 near pos +4..+8: 0x123b20 finds the nearest object and sets the wandering box around it (handler read) |
| main+0x122cd4 | 0x39400809 |  | verified | type 0x27 case: story flag bit Save+0x4a2ccc+(id>>3) bit id&7 (id u8 1..0xf9) set when +4 != 0 else cleared (handler read; 84 commands) |
| main+0x122e58 | 0xaa0003e8 |  | verified | type 0x2c WORLD case: NPC talk/mood id via 0x3b2360(chara +2, id +4 < 2999, float +6): per-chara talk record Save+0x93ba0+chara*0x38 (offline) (handler read) |
| main+0x122f98 | 0x79400401 |  | verified | effect 31 handler: m_sAISkipApproachPlayer (STGDAT); effect 32 at 0x122fd0 does m_sAISkipReactionTrans (jump-table target) |
| main+0x123094 | 0xd503237f |  | verified | type 0x36 WORLD case: NPC move to a block position (0x1370cc, 0x117d44) (handler read) |
| main+0x123160 | 0xd001a1e8 |  | verified | type 0x38 WORLD+save case: Save+0x4a26cc+stage*8 bit3 = (+2 != 0) for the current stage; spawns chara 0x2c (0x1c9dfc) if not spawned (handler read) |
| main+0x12344c | 0xd503237f |  | verified | type 0x0e WORLD case: place an NPC at a stage point (chara +2, point +4, sub +6, angle +8, n +0xa < 2000) via 0x1182d8 (handler read) |
| main+0x1364f4 | 0xd503237f |  | verified | kind-28 notice (SC, u8); callers only the Shop pane 0xf0f870 (lock bit 3 set) and the challenges pane (bit 2 set, notify(0) at 0xf056fc); opening the locked pane ends the lesson (caller scan) |
| main+0x1fb880 | 0xd503237f |  | verified | new-day hook: returns at once when GM+0x90 bit2 (visitor); else flags start-kind-11 quests in state 2 with prerequisites done, plus day-change world work (read in the code; clock callers 0x1f9a7c, 0x1f9f60) |
| main+0x274194 | 0xd503237f |  | verified | false when visitor and vt+0x1e0 set and vt+0x1f8(vt+0x218()) == 0; otherwise player record byte +0x104 != 0 (read in the code) |
| main+0x29205c | 0xd503237f |  | verified | (chara ctx, &cmd byte, params, priority) writes AIState Save+0x7b26e8+chara*0x1e0 (+0x40 command, +0x78 priority, refuses lower priority) then 0x336214; no host/visitor guard (static code reading read; the quest NPC effects 0x0b 0x0d 0x0e 0x1a 0x25 0x28 0x2b 0x34 0x36 all end here) |
| main+0x2d5b44 | 0x12003c28 |  | verified | (species id) true when the creature has a home record (UUID at +8/+0x10 not empty); selects the visitor mirror when a visitor (read in the code; condition type 3 reader) |
| main+0x31406c | 0xf9406d00 | `Action::ActionPickup` +0xbf0 | verified | loads the contents scheduler pointer (*(GM+0xd8)) just before calling 0x1355ec (later note: the scheduler is a pointer stored at GM+0xd8) |
| main+0x3b2360 | 0xd503237f |  | verified | quest effect 0x2c: only when the current scene is not valid: 0x3ad540(id, scene, 0) then timer = s0, on = s0 >= 0; a world effect skipped on members (listing) |
| main+0x4c0648 | 0x97efd727 | `Talk::TalkKindSelect` +0x3fc | verified | a visitor in the special session state (GM+0x90 bit 3) gets no talk (returns 0 here) |
| main+0x4c06d8 | 0x2a000328 | `Talk::TalkKindSelect` +0x48c | verified | talk handler: or of w25 and w0 - a visitor gets talk kind 10 or 11 (stranger lines) instead of the quest talk (disassembly of the talk handler; the or instruction decides the kind) |
| main+0x4cfe20 | 0x52800028 |  | likely | talk condition 0x19 site (move-immediate); setting x0 = 0 there makes the condition read 'not online' (capstone around the talk conditions; word is a mov of 1) |
| main+0x4d4860 | 0x37001da0 |  | likely | talk condition 0x60 site (test-bit branch); x0 = 0 makes it read 'not online' (capstone around the talk conditions) |
| main+0x613450 | 0x3829690a |  | verified | store of unique request state 2 (offered) (byte store of the state) |
| main+0x614420 | 0xaa1303e0 |  | verified | checker of request type 0x3b: count 0x6166d8(0x6114ec(slot)) >= target AND the holder creature's cell (0x121690(0x27d848(slot), box)) inside the row's box -> 0x613f5c state 4 (static code reading code read) |
| main+0x614720 | 0x382a6909 |  | verified | store of unique request state 4 (fulfilled) (byte store of the state) |
| main+0x6149f8 | 0x3829690a |  | verified | store of unique request state 3 (taken on) (byte store of the state) |
| main+0x618554 | 0x382a6909 | `Quest::UniqueRequestComplete` +0x250 | verified | the store of unique request state 5 (done) in the completion step; the call 0x618b00 (town goal) sits at 0x61858c (disassembly of the completion step) |
| main+0x61858c | 0xb4000040 | `Quest::UniqueRequestComplete` +0x288 | verified | cbz before the town goal call 0x618b00 in the unique completion step; x0 = 0 here skips the goal count (word b4000040 is a compare-and-branch on x0) |
| main+0x618884 | 0x34000628 | `Quest::UniqueRequestComplete` +0x580 | likely | in 0x618304: cbz w8 on the GM+0x12 byte; zero skips the UI trigger piece table 14 (static code reading 0x618874..0x618880 branches to 0x618948) |
| main+0x619590 | 0x7100053f | `Quest::UniqueRequestComplete` +0x128c | likely | in follow-up offer piece table 15: cmp w9,#1; b.hi - w9 = 2 returns at once without the talk (assembly read) |
| main+0x61f260 | 0x97e86119 | `Quest::GeneralRequestTick` +0x40 | verified | visitor test inside the general request tick; a visitor skips the per-area loop (type 9 upkeep); not the unique-request tick (later whole-function read corrected the census row) |
| main+0x620ba8 | 0x9400034e | `Resident::GeneralMirrorReader` +0x23c | verified | call of 0x6218e0(0, 1) in the kind-6 slot-1 reader (replay on the mirror; w3 = 1) (disassembly) |
| main+0x621be8 | 0xb4000040 | `Quest::GeneralRequestComplete` +0x308 | verified | cbz x0 before the town goal call; x0 = 0 skips the goal count (word b4000040) |
| main+0x621bec | 0x97ffdbc5 | `Quest::GeneralRequestComplete` +0x30c | verified | call of the town goal 0x618b00 in the general completion; the cbz before it is 0x621be8 (w21 = replay flag = w3 from 0x62192c) (disassembly; no flag test before the call) |
| main+0x621e54 | 0x97ffdd6f | `Quest::GeneralRequestComplete` +0x574 | verified | friendship call 0x619410 in general completion; skipped on a visitor by the tbnz at 0x621e44 (disassembly) |
| main+0x62a314 | 0x360002e0 | `Quest::RequestAcceptHandIn` +0x174 | verified | online talk flag block 0x62a314..0x62a36c / 0x62a390..0x62a3e8: ors +0x248 \|= 1 (accept) or \|= 2 (complete) on the talked creature's object when its byte +0x264 != 0 (disassembly) |
| main+0x62a404 | 0x97ffdd37 |  | verified | talk call of the general completion with w3 = 0; 0x62ab90 is the other talk call (disassembly) |
| main+0x62e0fc | 0x97ffcdf9 | `Resident::HostApplyGeneralStep` +0x58 | verified | host replay call of 0x6218e0 with w3 = 1 (disassembly) |
| main+0x63f428 | 0x97e7e0a7 | `Quest::StepHabitatCountChallenges` +0x488 | verified | baseline select: Cloud R+0xfd6ad4+k*6, own R+0x73c878+k*6, visitor CM+k*6+0x1549e (k=0x634ec4(CM,id)); a select, not a skip (body read; positive delta goes to 0x54fd60) |
| main+0x643934 | 0x97e7cf64 | `Quest::BuyItemsChallengeHandler` +0x74 | verified | visitor-and-not-Cloud skip (tbnz on the IsVisitor answer): return without counting a buy (Shape A skip read at this site) |


### Functions: Residents (town creatures)

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Resident::PairCrossTalk` | main+0x30fa0 | verified | static read; the only reader that checks GM+0x90 |
| `Resident::PairTalkLookup` | main+0x31e00 | likely | called by 0x30fa0 |
| `Resident::CreatureFreeCheck` | main+0x34b20 | verified | disassembly |
| `Resident::IsCharacterInTown` | main+0x49f40 | verified | read in the static code reading code; also 0x4a180 and 0x1b0100 |
| `Resident::IsCreatureTownBit3` | main+0x4a380 | verified | disassembly and call list |
| `Resident::PopulationDriver` | main+0xba8c0 | verified | read the static code reading |
| `Ability::CanDoSpecialtyWorkChara` | main+0x114108 | verified | read in the listing; one caller 0x7e4a60 (a vtable slot) |
| `Resident::IsPlainResidentChara` | main+0x1141b4 | verified | body read |
| `Ability::MaySpecialtyWork` | main+0x11421c | verified | branches and jump table 0x2805c4d read |
| `Home::TownRecordOnSpawn` | main+0x115ee4 | verified | read the static code reading |
| `Resident::IsRequest73CreatureInStoryScene` | main+0x13aaf4 | verified | disassembly |
| `Resident::IsCreatureAcquaintanceOf` | main+0x332c80 | verified | disassembly |
| `Resident::AddFriendshipGain` | main+0x3a89fc | verified | listing 0x3a89fc..0x3a8d40; comp: u16 +8 actor handle, u32 +0xc chara |
| `Resident::TickStorySkitTimer` | main+0x3ab5dc | verified | body read |
| `Resident::GetTalkRecord` | main+0x3acb4c | verified | body read |
| `Resident::HasUnfinishedUniqueRequest` | main+0x3b5624 | verified | body read |
| `Resident::GetActorQuestComponent` | main+0x3b7630 | verified | disassembly |
| `Resident::GetSelectedFriendRecord` | main+0x3b7708 | verified | listings |
| `Resident::IsFriendLevelForNameTag` | main+0x3b7bd8 | verified | listing 0x3b7bd8..0x3b7e44 |
| `Resident::GetThankMeter` | main+0x3b7ee8 | verified | listing |
| `Resident::AddAcquaintanceRing` | main+0x3b8128 | verified | disassembly |
| `Resident::AddMultiFollowRing` | main+0x3b8278 | verified | disassembly |
| `Resident::IsFriendRegistered173` | main+0x3b87f4 | verified | disassembly |
| `Resident::BefriendCreature` | main+0x3b9674 | verified | disassembly |
| `Resident::SettleNewCreature` | main+0x3b9b40 | verified | disassembly; 0x1be640 purpose guess |
| `Resident::AddFriendPoints` | main+0x3bb660 | verified | disassembly; only direct strh to +0x2c after the record getter |
| `Resident::AddThankPoints` | main+0x3bc034 | verified | disassembly |
| `Resident::RecalculateComfort` | main+0x3d6734 | verified | online, marks the actor for replication via 0x282dc4(&id, 0x17) |
| `Resident::GiveItemToCreature` | main+0x46e308 | verified | disassembly; online non-host needs +0x178 else returns (0x46e50c..0x46e5a0) |
| `Home::UpdateHomeAndTalkFlags` | main+0x4bc8c0 | verified | REA pseudocode read whole |
| `Resident::HostHandleRequestSetNpcParents` | main+0x54c5bc | verified | disassembly |
| `Resident::HostHandleRequestAcquaintance` | main+0x5524dc | verified | disassembly |
| `Home::ReadHomeComponent` | main+0x5a2600 | verified | used to confirm the +8/+0xa/+0xc fields |
| `Resident::UniqueMoveIn` | main+0x6191e8 | verified | read in the code |
| `Resident::AddFriendship` | main+0x619410 | likely | callee of 0x118b04 |
| `Resident::GetUniqueCharaOfActor` | main+0x61d068 | verified | callers 0x61ccc0 / 0x61d1ac / 0x3b5624 |
| `Resident::UniqueUnbind` | main+0x61d1ac | verified | body read |
| `Resident::CreatureGetMemberIndex` | main+0x666d64 | verified | vtable slot table |
| `Resident::RosterKindCaller` | main+0x9a3840 | verified | call graph |
| `Home::ArriveAtHomeFromActor` | main+0x9bde50 | verified | read the static code reading |
| `Home::HomeGuardedAccess` | main+0x9bdf50 | verified | corrected read |

### Globals: Residents (town creatures)

| Name | At | Sure | Evidence |
|---|---|---|---|
| `SpecialtyKindJumpTable` | main+0x2805c4d | verified | read |
| `ResidentActorVtable` | main+0x322f7f8 | verified | pool described in the actor pool note |
| `CharacterMgrPtr` | main+0x3561708 | verified | created in world setup 0xae380 at 0xaedfc |

### Fields: Residents (town creatures)

| Name | At | Sure | Evidence |
|---|---|---|---|
| `AIState.kind` | +0x8 (1 bytes) | verified | static read |
| `AIState.is_valid_data` | +0xb (1 bytes) | verified | serializer 0x5eba00 field table |
| `CharacterStatus.position` | +0x10 (16 bytes) | verified | serializer fields |
| `Feeling.desire_values` | +0x8 (4 bytes) | verified | 0x3e6040 tests each value against 0x15 (21) for desires 0x36fc0(n) allows |
| `ResidentActor.replication_writer` | +0x3d0a (1 bytes) | verified | replication receive 0x28a560 |
| `ResidentActor.owner` | +0x3d0c (1 bytes) | verified | setter 0x2af34c and take check 0x476100 |
| `Save.home_records_own` | +0x8b860 (32 bytes) | verified | corrected read of 0x2c6bc0 |
| `Save.town_record` | +0x4a27cc (1024 bytes) | verified | serializer x20+300; readers 0x49f40 and others; writers effects 0x06, 0x10, 0x26, 0x2f, 0x37, 0x38 |
| `Save.town_target_stage` | +0x4a32e0 (1024 bytes) | verified | serializer x20+3136 |
| `Save.home_records_mirror` | +0x154e468 (32 bytes) | verified | corrected read of 0x2c6bc0 |

### Hook sites: Residents (town creatures)

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x1b2f40 | 0xd503237f |  | verified | population candidates: start from the roster flag, then home stage == current or 0x2872a0 == stage, home type (read the static code reading) |
| main+0x1c8fe0 | 0xf00195c8 |  | verified | resident spawner for chara 0..0x415: needs AI record, species flag, resident owner, home == current stage, then 0x1c9dfc(0,c,1,0) (callers 0xb3b60 and 0xba8c0) |
| main+0x1c9ae0 | 0xd503237f |  | verified | random wanderer spawner; same candidate rule as the batch (read the static code reading) |
| main+0x1c9dfc | 0xd503237f |  | verified | (0, data id, ...): creates the character unless it exists; creates in any stage when home stage is 32..257, else only when home == current stage (read in the static code reading code (0x282f18, 0x2834e4, 0x28cc60, 0x284b10)) |
| main+0x27d848 | 0xd503237f |  | verified | (&u16 actor id) returns the actor's u16 +0x39f0 (data id, resident path vt+0x410) or +0x2ba4 (vt+0x420 path), 0 if none; not the idx (static code reading; 0x1355ec uses it as a 1..0x3fe key) |
| main+0x282f18 | 0x11001000 |  | verified | returns x + 4: town record idx -> per-character array index (read in the code) |
| main+0x2834e4 | 0x7110641f |  | verified | getter of CharacterStatus m_id (rows of data slot 0x4e are character data ids) (read in code) |
| main+0x283584 | 0xd503237f |  | likely | (actor): reads the character row (slot 0x4e), home (actor+0x3538), RS (actor+0x3080); calls 0x3d6734 and 0x2b057c, builds the environment play report (callers 0x283180 (island tally), 0x2a0998 (actor slot +0x4d0), 0x2a2a3c) |
| main+0x28407c | 0xd503237f |  | verified | (idx) -> points from table 1105[comfort score], doubled-by-tuning when the table 469 row flag bit 1 is set (levels 0..5 give 0,0,1,2,5,10 points) |
| main+0x2844c0 | 0x71100008 |  | verified | (w0 idx, x1 u8 *out) <0x400 -> 0; 0x400..0x40e -> 1 with *out = (idx-0x400)/3; 0x40f -> 2; 0x410..0x415 -> 3; else 0 (body read) |
| main+0x284a68 | 0xd503237f |  | verified | (chara): reads m_Home +0xc (3-way base select) (read the static code reading) |
| main+0x284b10 | 0xd503237f |  | verified | (chara <0x41b) -> u8 home stage at +0x16 of the character row (own R+0x8b860+chara*0x20, visitor R+0x154e468, Cloud R+0xadcdf8) (read in the static code reading code) |
| main+0x284ef4 | 0xd503237f |  | verified | (comp) off shared island: the selected record (own, or a visitor's copy R+0x14c2d28) has parents == own user id; on shared island: parents == own id and +0x178 == 0 (disassembly) |
| main+0x285434 | 0xd503237f |  | verified | (&u16 actor id) finds the actor, reads data id (+0x39f0, or +0x2ba4 on the vt+0x420 path), looks up table slot 0x4e (table 469) and returns row u16 +0x12 = the creature species id; not a per-NPC key (static code reading; table 469 has 412 rows but 411 distinct species ids (rows 352/353 share 375, row 165 gives 0)) |
| main+0x286de4 | 0xb0018fe8 |  | verified | (&u16 handle) true when PM has the actor, vt+0x1d8 true, resident component vt+0x410 non-null and u16 +0x39f2 (idx) < 0x400 or > 0x415; 70 callers, 54 inline it with the visitor bit and 0x77ecb0 (test read) |
| main+0x2872a0 | 0xd503237f |  | verified | (chara): stage the character is in: offline, record bit0 and target valid -> target if equal to stage-now else home stage; else m_Home +0x16/+0x17/+0xc (read the static code reading) |
| main+0x287588 | 0x51001000 |  | verified | (chara): town-record index = chara - 4 (0x282f18(x) returns x + 4 for the reverse) (read the static code reading) |
| main+0x28a560 | 0xd503237f |  | verified | slot 21 receive 0x548988 calls it with *(GOT 0x3483bd0) on a visitor only; unknown kind-2 actors are created by 0x28aae0; known ones updated by 0x28af30 when the owner byte +0x3d0a matches and sequence +0x3d08 is newer, or when this member does not own the actor (static code reading) |
| main+0x28af30 | 0xd503237f |  | verified | visitor only: by dirty bits writes owner +0x27fa, AI kind (0x2a6580 / 0x2a66fc), components, Wandering record Save+0x779028+chara*0x40 +0x34, AIState +0x18a/+0x18c/+0x190; never AIState +0x40/+0x78 (static code reading) |
| main+0x28ccc8 | 0xb40005e1 |  | likely | (CM, actor, w2, w3): despawn; argument meaning likely (24 callers: quest effect 0x0f, population 0x1b8f60 / 0x1be500 / 0x1cad60, Link Play 0x54c228) |
| main+0x28d440 | 0xd503237f |  | verified | (PM, slot, w2 = data id 1..0x3ff, w3 = idx ...) checks the data id (row of table slot 0x4e) and calls the actor init vt+0x4a8 (0x295600) with data id and idx; actor id = 0x2000 + pool slot (0x28d6f8) (capstone 0x28d4b0..0x28d76c) |
| main+0x294f20 | 0xd503237f |  | verified | constructs a kind-2 actor in its pool slot: base ctor 0x261900, then about 40 component objects at +0x2800..+0x3830, each {vtable, u16 actor id +8, u32 chara +0xc} (comfort record +0x3080, Home +0x3538, AIState +0x2830, CharacterStatus +0x3820) |
| main+0x295600 | 0xd503237f |  | likely | resident init that binds the chara's unique requests (0x61ccc0) (named as caller) |
| main+0x296770 | 0xd503237f |  | verified | (comp, &uid) sets friend record +0x8..+0x17 = uid (0x296afc) for host / offline / GM+0x11, then IsHost tail 0x4b1d54(GM+0x3bb620, 0xb, chara, 0); a member writes nothing and sends RequestSetNPCParents only for idx 0x400..0x40e on shared island; returns for null uid or a record that has parents; callers 0x295600, 0x29722c, 0x3b9674, 0x54c5bc (disassembly 0x296824, 0x2968d8, 0x296b4c) |
| main+0x296bc8 | 0xd503237f |  | verified | (comp, &uid) online, not GM+0x11 bit 0, uid == own, data id 1..0x3ff, idx +0x39f2 in 0x400..0x40e: a visitor sends RequestAcquaintance carrying its own record's ring (own R+0x120 + (data id + 4)*0x180 + 0x31..) (disassembly) |
| main+0x29722c | 0xd503237f |  | verified | resident class vtable 0x322f7f8 slot 150 (+0x4b0); called by the A press 0x31347c (0x3140dc, 0x31420c); calls 0x296bc8 (vtable table and call list) |
| main+0x298758 | 0xd503237f |  | verified | (chara, kind): stores AIState +0x8 = kind and sets +0xb (roster flag m_isValidData) = kind in 1..0xdf; host raises game event kind 0xb when it changes; callers 0x9a3840 (from 0xbcde0), 0x28af30, 0x322f18 (static read) |
| main+0x2a0b40 | 0xd503237f |  | verified | resident class vtable 0x322f7f8 slot 155 (+0x4d8); skips 0x2a203c / 0x2a25c0 when w4 bit 0 set (0x2a10b8) or actor +0x26a bit 6; one attributed caller 0x2aec60 (IsHost only, w4 = 1) (disassembly; other callers unread) |
| main+0x2a25c0 | 0xd503237f |  | verified | (comp, &uid) picks the record (Cloud / own / visitor copy), 0x3b8128; if added and IsHost: 0x282dc4(&actor id, 3); a host on shared island for idx 0x400..0x40e also adds to the own record; callers 0x4eab20, 0x2a0b40 (at 0x2a10e0), 0x5524dc, 0x296bc8 (disassembly and call list) |
| main+0x2a6580 | 0xd503237f |  | verified | (actor, kind): same store as 0x298758 for an actor (static read) |
| main+0x2a66fc | 0xd503237f |  | verified | (actor, w1) AIState +0xa = w1 (actor +0x283c chara); host then posts a 0x5345a0 job; 0x29872c / 0x298758 are siblings (0x298758 writes +0x8 / roster flag +0xb, host raises kind 0xb w3 = 2) (call table scan; state meanings unread) |
| main+0x2ad1e0 | 0xd503237f |  | likely | second writer of friend +0x2c (strh at 0x2ad644 / 0x2ad6a0), called by 0x28af30: a replication reader with flag bits, not a gain (disassembly) |
| main+0x2af768 | 0xd503237f |  | verified | (home, type, house, stage) -> 0x2c6bc0(chara, type, house, stage) writes m_Home +8 type and +0xc stage (static code reading code read) |
| main+0x2b057c | 0xd503237f |  | verified | same three-way home-record select (own island / host / visitor) as 0x3d6734 for the comfort record (read of the select) |
| main+0x2b32a0 | 0xd503237f |  | verified | function whose select at 0x2b3560 picks the ResidentSatisfaction record (stride 0x610: Cloud R+0xaf36e8 / copy R+0x1564d58 / own R+0xa2150), not talk (listing 0x2b3560..0x2b35b8) |
| main+0x2c0998 | 0xf0018e09 |  | verified | (_, i): byte root+0x7b26e8 + (i+4)*0x1e0 + 0xb: the character exists in this world; population needs it before spawning (read the static code reading) |
| main+0x2c09c8 | 0xd503237f |  | verified | (chara): u8 m_nHomeType (+8); chara > 0x419 reads record 0 (read the static code reading) |
| main+0x2c0a70 | 0xd503237f |  | verified | (chara): u16 m_uHomeUniqueID (+0xa, the house id) (read the static code reading) |
| main+0x2c17c0 | 0xd503237f |  | verified | (CM) per frame from CM frame 0x2ca740: every 30 frames a pass over idx 0..0x415, 40 per frame (cursor CM+0x800a4) (valid residents recalculated via 0x283180; totals to CM+0x80094+bank*4, levels CM+0x8009c+bank*4; ends with 0x63d32c(GM+0x18) and 0x63d660) |
| main+0x2c2480 | 0xd503237f |  | verified | called by 0x1182d8 (quest effects 0x0e/0x35 when the chara is not spawned); on a visitor with GM+0x28 != 0 it builds RequestCreateNPC (vt *(GOT 0x3482ec0)+0x10), sends it to the host with 0x53f300 and returns null; otherwise creates the actor (0x2cb62c) (call graph and send branch read) |
| main+0x2c2e80 | 0xd503237f |  | verified | (CM, idx, w2, w3, w4 = 0x387, x5, x6): visitor sends a create request to the host (0x53f300) and returns 0; else checks AIState and that no actor with this idx exists, then 0x28c6c0 -> 0x28d440 (0x28d440 takes a pool slot, ctor 0x294f20, init 0x295600) |
| main+0x2c6bc0 | 0xd503237f |  | verified | home record base select: root+0x8b860+chara*0x20 when not a visitor (0x376c4()==0, also the host of a session); root+0x154e468+chara*0x20 when a visitor (corrected read of the select) |
| main+0x2c9884 | 0xd0018dc9 |  | verified | (chara): three u16 at root+0x741a38 + chara*0x48 +8/+0xa/+0xc: the home block position in the stage character data (read the static code reading) |
| main+0x2d0200 | 0x36005462 |  | verified | population reader that uses the roster flag constant 0x7b26f3 (only 0x57fc10, 0x57e3d4 and this use it) (constant scan) |
| main+0x3b7ccc | 0x940f1bf9 | `Resident::IsFriendLevelForNameTag` +0xf4 | verified | progress display Cloud test: Cloud shows the real tier from the own friend record, elsewhere 0 (town-vs-story site table) |
| main+0x4ab354 | 0x940b4e57 | `Script::CallbackSlot175SetFriendFlag` +0xec | verified | callback 174 (friend flag) Cloud test: on 0x11 the Cloud record R+0xa516b8 is used, else the host copy (town-vs-story site table) |


### Functions: Creatures and forms

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Creature::IsCreatureCanEat` | main+0x3a6e0 | verified | disassembly |
| `Player::ActorHandleFromCharaId` | main+0x4cd90 | verified | read inside 0x86e704 |
| `Creature::IsHabitatListOn` | main+0xbba2c | verified | read |
| `Creature::IsCreatureNearPlayer` | main+0x1106f0 | verified | whole-image xrefs: three sites, no data reference |
| `Creature::ShowFirstHabitatTip` | main+0x1108e8 | verified | read |
| `Creature::DexSetterGate` | main+0x11672c | likely | named in the setters table |
| `Creature::WildPopReaderA` | main+0x117320 | guess | named as a caller of 0x5f9d4c/0x5f9d6c |
| `Resident::SetPopFlags` | main+0x11752c | likely | read in the code |
| `Script::IssueWalkOrder` | main+0x117d44 | verified | static code reading read |
| `Creature::IsResidentInBox` | main+0x121690 | verified | static code reading code read; further gates 0x29d8a0 / 0x2a3d6c / 0x2a6ba0 / 0x2a6b20 not read |
| `Creature::EditEventWildPop` | main+0x1240dc | verified | callers 0x123008 and the script interpreter case 0xc1e; removal clears via 0x9597c0 |
| `Creature::CreatureAiStateTick` | main+0x31bc10 | verified | gates read at the function head; being the reader that carries a walk out is likely |
| `Creature::ReadAiStateOrder` | main+0x31d05c | verified | read by the AI state tick; 17 other +0x40 readers (0x323068, 0x323384, 0x3289e4, 0x33d094 ...) not read |
| `Creature::GetFriendshipPoints` | main+0x31fb00 | likely | listed among the own-creature test sites |
| `Creature::IsCreaturePresentInArea` | main+0x3327d4 | verified | hand pass |
| `Creature::CreatureEats` | main+0x333be0 | verified | disassembly 0x333cd4..0x333eec |
| `Creature::GetCreatureComponent` | main+0x333f10 | verified | listing 0x333f10..0x333f9c |
| `Creature::CreatureEatReaction` | main+0x333fa0 | verified | stores read; action id meaning unread |
| `Creature::CopyOrderToAiState` | main+0x336214 | verified | called by 0x29205c |
| `Talk::WriteTalkParam0xC` | main+0x339d60 | likely | data-flow pass over the function |
| `Creature::SetWorkPart` | main+0x33a368 | verified | read; callers 0x339d60, 0x33aa9c, 0x350710, 0x350c50 |
| `Creature::ClearWorkRow` | main+0x33aa9c | likely | named as a caller of 0x33a368 |
| `Creature::WorkAiNodeA` | main+0x34f100 | likely | named as a caller of 0x859b78 |
| `Creature::WorkAiNodeB` | main+0x350710 | likely | named as a caller of 0x859b78 and 0x33a368 |
| `Creature::WorkAiNodeC` | main+0x350c50 | likely | named as a caller of 0x33a368 |
| `Creature::CreatureActionReport9` | main+0x36f2bc | verified | table contents read; disassembly |
| `Talk::ReadTalkArmed` | main+0x3acbf0 | verified | data-flow pass |
| `Creature::ApplyTalkArmedFlag` | main+0x3ad29c | verified | pseudocode read |
| `Talk::ReadTalkParam0xF` | main+0x3add24 | verified | data-flow pass |
| `Talk::HostOnlyTalkStep` | main+0x3ae37c | verified | whole function read |
| `Talk::SelectStorySkitRecord` | main+0x3b2278 | verified | listing read whole |
| `Talk::ReadTalkArmed2` | main+0x3b3034 | verified | data-flow pass |
| `Talk::WriteTalkParam0xE` | main+0x3b30e4 | verified | data-flow pass |
| `Talk::WriteTalkParam0x11` | main+0x3b3244 | verified | data-flow pass |
| `Creature::TalkEndRegisterCreature` | main+0x3b88b4 | verified | Craft Anything read |
| `Creature::GetDexByteBit1` | main+0x3b8fac | verified | read |
| `Creature::GetDexByteBit0` | main+0x3b9024 | verified | read |
| `Creature::QueueDexScene` | main+0x3b9060 | verified | record fields read (+0 0xe7e, +0x660 callback, +0x668 actor, +0x128 creature) |
| `Creature::SetReplicatedField` | main+0x3c294c | likely | read via 0x33a368 |
| `Creature::QueueNewHabitatOffer` | main+0x45f2a0 | verified | offer record layout read in the static code reading code; placed index > 1023 returns at once |
| `Talk::SetTalkParam0x11Multi` | main+0x4a5040 | verified | data-flow pass |
| `Creature::RegisterAtTalkEnd_Alt` | main+0x4a9920 | likely | listed as caller |
| `Talk::SetTalkParams0xE0xF` | main+0x4ab3d4 | verified | REA pseudocode whole |
| `Creature::CreatureToDexNumber` | main+0x4acc20 | likely | named with the table mapping |
| `Talk::ResetTalkParams0xE0xF` | main+0x4bbde0 | verified | listing |
| `Talk::ClearTalkArmed` | main+0x4bd420 | verified | data-flow pass |
| `LinkPlay::ReceiveRequestCreateNpc` | main+0x54bacc | verified | body read |
| `Creature::GetDexByteBit2` | main+0x5bd458 | verified | read |
| `Creature::GetDexByteBit3` | main+0x5bd494 | verified | read |
| `Creature::SetDexByteBit0` | main+0x5bd4d0 | verified | read |
| `Creature::SetDexByteBit1` | main+0x5bd558 | verified | read |
| `Creature::SetDexByteBit2` | main+0x5bd5e0 | verified | read |
| `Creature::SetDexByteBit3` | main+0x5bd668 | verified | read |
| `Creature::IsHabitatShown` | main+0x5c03d8 | verified | listing |
| `Creature::GetHabitatBit` | main+0x5c0418 | likely | named with the habitat byte readers |
| `Creature::SetHabitatFoundBit` | main+0x5d11e4 | verified | read |
| `Save::SerializeTalkComponentRecord` | main+0x5eb6c0 | verified | read whole; field names are its string arguments |
| `Creature::WildPopEntryAccessA` | main+0x5f9d4c | guess | named as the table readers |
| `Creature::WildPopEntryAccessB` | main+0x5f9d6c | guess | named as the table readers |
| `Creature::ReplicatedDexBit2` | main+0x620f84 | verified | calls read |
| `Creature::RescanHabitatTally` | main+0x651400 | verified | static code reading code read |
| `Creature::ResetHabitatTally` | main+0x651f80 | verified | static code reading code read |
| `Creature::HabitatTallyAdd` | main+0x652dc0 | verified | static code reading code read; no role gate seen |
| `Creature::ReplicatedDexBit2_Alt` | main+0x654080 | verified | calls read |
| `Creature::IsMotionPackLoaded` | main+0x8d1130 | verified | used in runs |
| `Creature::AddMotionSetUser` | main+0x8d11c0 | verified | list walk and runs |
| `Creature::RemoveMotionSetUser` | main+0x8d1380 | verified | paired with 0x8d11c0 |
| `Creature::ReleaseMotionPack` | main+0x8d2420 | verified | paired with the request |
| `Creature::HabitatTipCondition` | main+0x9533c0 | guess | named in 0x1108e8 |
| `Creature::HabitatExistsForPop` | main+0x955aa0 | guess | named with the spawn conditions |
| `Creature::HabitatFindNonZeroSlot` | main+0x956be0 | likely | named in 0x957588 |
| `Creature::HabitatBuildFind` | main+0x957588 | verified | listing read; caller 0x95820c |
| `Creature::ClearPlacedObjectPopFlag` | main+0x9597c0 | likely | called by 0x1240dc on removal |
| `Creature::ShowHabitatFromRecordList` | main+0x9598c0 | verified | read in the static code reading code; never reads the save table |
| `Creature::ValidateHabitatRecord` | main+0x989e90 | verified | read in the static code reading code |
| `Creature::GetCreatureName` | main+0xa34cc8 | verified | names seen right in the notice and a settings row |
| `Creature::SetHabitatHintFound` | main+0xa96e28 | verified | callers |
| `Creature::MarkHabitatFound` | main+0xa96f5c | verified | calls read |
| `Creature::HasHabitatHint` | main+0xa96fe8 | verified | listing |
| `Creature::SetCreatureHint` | main+0xa970a0 | verified | callers |
| `Creature::IsHabitatFound` | main+0xa9731c | verified | listing |
| `Creature::SetHabitatHintsAll` | main+0xa97360 | verified | callers |
| `Creature::GetDexBitsByCreatureA` | main+0xa9767c | likely | listed as a by-creature reader |
| `Creature::GetDexBitsByCreatureB` | main+0xa97730 | likely | listed as a by-creature reader |
| `Creature::SetHabitatSceneShown` | main+0xa9802c | verified | read |
| `Creature::HabitatSceneGate` | main+0xa98098 | guess | named in the detection flow |
| `Creature::GetDexBitsByCreatureC` | main+0xa98148 | likely | listed as a by-creature reader |
| `Creature::GetDexBitsByCreatureD` | main+0xa981fc | likely | listed as a by-creature reader |
| `Creature::SetDexBit0` | main+0xa982b0 | verified | calls read; callers 0x3b88b4, 0x480868 |
| `Creature::SetDexBit1` | main+0xa983d4 | verified | calls read; callers 0x3b88b4, 0x480868 |
| `Creature::SetDexBit2` | main+0xa984e4 | verified | callers 0x480868, 0x4a9920, 0x620f84, 0x654080 |
| `Creature::SetDexBit3` | main+0xa985c8 | verified | callers 0x1c1e60 (trace investigate), 0x480868, 0x9c1df8 (obtain) |
| `Creature::SendCreatureLogReport` | main+0x1136720 | verified | read |

### Globals: Creatures and forms

| Name | At | Sure | Evidence |
|---|---|---|---|
| `OrderVtablePtr` | main+0x3484250 | likely | read in 0x117d44 |
| `MotionPackMgr` | main+0x3561738 | verified | requesting the pack made a creature form appear |
| `MotionSetList` | main+0x35619e8 | verified | list walk as in 0x8d11c0 |
| `DefaultParentBytes` | main+0x3561b40 | likely | compare at 0xbd2e0..0xbd2f0 |
| `AiCommandSlotStandIn` | main+0x3568a50 | likely | static code reading read |

### Fields: Creatures and forms

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Actor.name_id` | +0x39f0 (2 bytes) | verified | names right for several creatures in a copy run |
| `CreateComponent.target_vec` | +0xd0 (16 bytes) | verified | setter and tick read |
| `GameMgr.habitat_list_flags` | +0x8f (1 bytes) | verified | read in 0xbba2c |
| `PlayerMgr.creature_pool` | +0x18 (8 bytes) | verified | allocation size 0xf4800 |
| `PlayerMgr.creature_actor_table` | +0x50 (8 bytes) | verified | lookup body |
| `PlayerMgr.creature_handle_array` | +0x36e (2 bytes) | verified | init descriptors |
| `ResidentActor.data_id` | +0x39f0 (2 bytes) | verified | used by 0x61d068 and the name lookup |
| `Save.habitat_tip_flags` | +0x6d8029 (1 bytes) | verified | read in 0x1108e8 |
| `Save.skill_history` | +0x6d82f0 (8 bytes) | verified | effect 02 |
| `Save.habitat_hints` | +0x6d85a4 (1 bytes) | verified | reader 0xa96fe8 |
| `Save.creature_history` | +0x6d8624 (129 bytes) | verified | effects 05 and 14 |
| `Save.habitat_history` | +0x6f89a4 (6000 bytes) | verified | read in 0x5d11e4, 0x5c03d8/0x5c0418, 0xa96f5c |
| `Save.creature_history_6fa1a4` | +0x6fa1a4 (1 bytes) | verified | 0xa982b0..0xa985c8 via 0x5bd4d0..0x5bd668 |
| `Save.placed_habitat_row` | +0xa44a98 (40 bytes) | verified | read in 0x959d00 and used by 0x9598c0/0x95820c |
| `TalkRecord.walk_timer` | +0x8 (4 bytes) | verified | serializer and replication |
| `TalkRecord.value_c` | +0xc (2 bytes) | likely | data-flow pass |
| `TalkRecord.value_e` | +0xe (1 bytes) | verified | data-flow pass |
| `TalkRecord.value_f` | +0xf (1 bytes) | verified | data-flow pass |
| `TalkRecord.event_talk_armed` | +0x10 (1 bytes) | verified | data-flow pass and replication |
| `TalkRecord.unnamed_argument` | +0x11 (1 bytes) | verified | data-flow pass |
| `TalkRecord.story_skit_timer` | +0x14 (4 bytes) | verified | serializer 0x5eb6c0 |
| `TalkRecord.have_story_skit_timer` | +0x18 (1 bytes) | verified | serializer |
| `TalkRecord.story_skit` | +0x1a (2 bytes) | verified | serializer |
| `TalkRecord.story_skit_contents` | +0x1c (2 bytes) | verified | serializer |
| `TalkRecord.story_skit_talk_menu` | +0x1e (10 bytes) | verified | serializer |
| `TalkRecord.story_skit_talk_menu_text` | +0x28 (10 bytes) | verified | serializer |

### Hook sites: Creatures and forms

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x1b44e0 | 0xd503237f |  | guess | reads the event wild-pop table (named as a caller of 0x5f9d4c/0x5f9d6c) |
| main+0x1b4ae8 | 0x71004c5f |  | verified | habitat spawn: after creating writes the home record with 0x2af768(home, 1, 0, 0) so it is type 1, stage 0 (fresh, undiscovered); a visitor only sends RequestCreateNPC via 0x2c2480 and returns 0 (static code reading code read) |
| main+0x1b5948 | 0x51000429 |  | verified | spawns a creature for a wild-pop entry (host row 1b6024) (called by 0x1ba440) |
| main+0x1ba440 | 0xf0019d28 |  | verified | polled pass over the 10 wild-pop entries: timer += dt, spawn via 0x1b5948 when the delay passes and the habitat exists; authority only (GM+0x90 bit 2) (read; census row 1ba488) |
| main+0x1bed78 | 0x52800c08 |  | likely | lookup of a population slot by key; used by 0x460e60 (read via 0x460e60) |
| main+0x1c0740 | 0xd503237f |  | verified | area-load anchored trace spawns (non-visitor only, from 0xb3b60) (trace manager study) |
| main+0x1c0f08 | 0xd503237f |  | verified | spawns a trace mark (random or beside a placed object) (trace manager study) |
| main+0x1c1e60 | 0xd503237f |  | verified | (TM, idx, slot) investigate a trace: own creature/habitat history bits, hint message, removes matching traces (0x1c0520); only caller 0x31347c at 0x313a4c (call chain and target case read) |
| main+0x1c2c60 | 0xd503237f |  | verified | trace pair picker from the player's own history (trace manager study) |
| main+0x1caa60 | 0x7100043f |  | verified | population batch; skipped when mask bit 31 is set (Spectator pattern) (tbnz on bit 31 at entry) |
| main+0x1cad60 | 0xd503237f |  | verified | habitat/home recompute (writes the home record via 0x2c6bc0); skipped when mask bit 31 is set (tbnz on bit 31) |
| main+0x2159c0 | 0x90019a68 |  | likely | sender of a talk-end entry to the host; passes only on a visitor with a local player (journal watcher analysis) |
| main+0x2197a0 | 0xd503237f |  | verified | host apply of a visitor's talk-end entry; entry flag bit 31 (0x21ca9c) -> 0x2c4894 (component) -> 0x3ad29c(comp,1); also re-runs friendship stores and item arms on 0x11 (listing) |
| main+0x21c46c | 0x12000003 | main+0x2197a0 +0x2ccc | likely | mid-function point of the host's talk-end apply where the host re-runs a gift (second gift path) (named as the gift re-run midpoint) |
| main+0x23f2c4 | 0x9401170c | main+0x23f000 +0x2c4 | verified | bl 0x284ef4 (own-creature test) in the per-frame actor scan; queues events via 0x45d5a0 with no role test; return 0x23f2c8 (47-site classification) |
| main+0x266b30 | 0xd503237f |  | verified | (dt, comp) per-frame tick of comp actor+0x20b0: counts +0xf8 down; at 0 and IsMine re-marks property 0x13 and clears actor+0x2427 bit 7 (body read) |
| main+0x276540 | 0xf95d2808 |  | verified | (resident) -> creature object: +0x3a50 else GM+0xa0 list (+0x38.., count +0x458 - 4) entry whose +8 == resident; 0 if none (disassembly) |
| main+0x27cad0 | 0xd503237f |  | verified | character setup; at 0x27cbd0 stores the character number whose motions it plays (x19 = character, w8 = number, from table row u16 at +0xd8) (observed through an inline hook in a run) |
| main+0x27cbd0 | 0x791d2b28 | main+0x27cad0 +0x100 | verified | store of the character number whose motions the character plays (x19 = character, w8 = number) (inline hook point in runs) |
| main+0x282284 | 0xd503237f |  | verified | (handle) -> actor vt+0x410 part (work part +0x2cc8, default 0x3567b30) (read inside 0x86e704) |
| main+0x284d20 | 0xd503237f |  | verified | (&id) never returns null: the creature record's +8 16 bytes (its parents' user id) from the table R+0xa516b8+idx*0x180 or the visiting copy (disassembly) |
| main+0x28538c | 0xd503237f |  | verified | (comp) byte +0x178 of the character's record, picked by Cloud (R+0xa516b8), visitor (R+0x14c2d28) or own (R+0x120) copy (static code reading) |
| main+0x286c48 | 0xb0018fe8 |  | verified | (&id) bit 0 = the creature's index (+0x39f2 of vt+0x410 object) is in 0x400..0x40e; a resident reads 0 (disassembly) |
| main+0x28a278 | 0xd503237f |  | verified | (actor, stream, flags) property apply (only when not IsMine): actor+0x2814, 0x2aa4a0(actor+0x2ce8), 0x2aa774(actor+0x3478), cell, CharacterStatus +0x28/+0x29 (body read; field meanings unknown) |
| main+0x28cc60 | 0x12003c28 |  | likely | actor lookup by creature data id; null when the creature is not loaded (used by condition handlers and release actions) |
| main+0x28d940 | 0xd503237f |  | verified | (comp = actor+0x20b0, vec*) sets comp+0xd0 vec, clears +0x105, timer +0xf8; when IsMine marks property 0x13 for all members and sets actor+0x2427 bit 7 (body read) |
| main+0x291fcc | 0xd503237f |  | verified | (&u16 actor id) -> actor part +0x2830 (the AI command slot), or the stand-in main+0x3568a50 when the actor / part is missing (static code reading read: 0x281360 actor, vt+0x1d8 test, vt+0x408 part) |
| main+0x29dcc4 | 0x97f818fe | main+0x29d910 +0x3b4 | verified | calls IsHost; 0x29dcc8 tbz w0 is the only reader: host arm tests campaign bit 0 then state 4, else runs 0x168e4(w20) and 0x23fb4c(x19+0x27fe) (disassembly read) |
| main+0x2af34c | 0x39400028 |  | verified | resident vt+0x470 (actor, &idx u8): returns when idx+1 > 4 (0xff passes); writes u8 actor+0x3d0c = idx; broadcasts SyncCharacterOwnership 0x5345a0 only when the byte changed and IsHost (0x2af390, 0x2af3a0) (static code reading read ) |
| main+0x2c2160 | 0xd503237f |  | verified | (mgr) host drain of queued create requests (count mgr+0x83480, pointers +0x83488; request +0x10 pos, +0x24 data id); calls 0x2c2480 (body read) |
| main+0x2c7d44 | 0xd503237f |  | verified | (mgr, cat, on, cell, idx) visitor -> nothing; cat 0x13 -> 0x2c7dfc(mgr, on, cell, idx); cat 2: on -> 0x2c7f5c(mgr, cell, idx, &out), off -> 0x2c83a0(mgr, cell, idx); other cats nothing (listing) |
| main+0x2c7dfc | 0xd503237f |  | verified | (mgr, on, cell, idx) gimmick at the cell ([GOT 0x3483b98], 0x753200), kind 1..0x1ff with kind row +0x11 == 0x13; on -> 0x2c7f5c, off -> 0x2c83a0 (id = empty id [GOT 0x3482ef8]); then 0x7599d8(obj, &id, idx) (listing) |
| main+0x2c7f5c | 0xd503237f |  | likely | (mgr, cell, idx, &out u16) finds the player character among PM+0x30..+0x48 with vt+0x4a8 == idx, reads u16 +0x27fe, 0x2c8600 picks a character id, binds struct +0x36f8 (+0x10 = idx, spot +0x18/+0x1a/+0x1c from the position /100, event 0x1d via 0x282dc4) unless +0x10 < 4 already; writes the id to *out; fills a request at x20 (kind 0x52, 0x330614) (listing 0x2c7f5c..0x2c8388) |
| main+0x2c83a0 | 0xd503237f |  | likely | (?, ?, idx) for each u16 id in PM+0x2b8 (count s32 +0x2c4; fallback +0x2cc) valid ids: 0x281360(PM, &id) -> character; vt+0x1d8 true -> vt+0x408 part, struct +0x36f8 (fallback 0x3567e28): byte +0x10 == idx -> +0x10 = 0xff, +0x12..+0x25 cleared, 0x282dc4(&char+8 id, 0x1d) (listing 0x2c83a0..0x2c8510) |
| main+0x2cc660 | 0xd503237f |  | verified | per-chara reset of all 13 families (callers 0x2cc600, 0x2cd67c); talk record cleared whole: +8 u64, +0x10 u16, +0x14 = -1.0, +0x18, +0x1a..+0x31 (REA pseudocode read whole) |
| main+0x2ccb30 | 0x9412c860 | main+0x2cc660 +0x4d0 | verified | bl IsCloudIslandStage of the talk-record select in the per-chara reset (chara index w19; index >= 0x41a uses record 0; Cloud arm base R+0xae5138, stride 0x38) (capstone on the image) |
| main+0x2cfe40 | 0xd503237f |  | guess | touches own, mirror and Cloud Friend / RS offsets with no stage test; bases x0+0x7f000 and R+0x741000, calls 0x669d44 / 0x13aa20 / 0x332f7c / 0x281360 (hand look only, attribution guessed) |
| main+0x313a4c | 0x97fab905 | `Action::ActionPickup` +0x5d0 | verified | call to InvestigateTrace (0x1c1e60), the only caller (cross-reference) |
| main+0x3af844 | 0x97fff4c2 |  | verified | only caller of 0x3acb4c; reads talk +0x10; 0x3af850 right after computes 1 on Cloud, else 1 offline/GameShare, else host and the component +0x10 (host-only extra) (listing) |
| main+0x3b8ee4 | 0x97fb3004 | `Creature::TalkEndRegisterCreature` +0x630 | verified | bl 0x284ef4 in the talk-end step (second site): float 180.0 at +0x7f79c, 0x27d848 / 0x2400e0 / 0x3b9060; return 0x3b8ee8 (classification) |
| main+0x3b9170 | 0x79400028 | `Creature::QueueDexScene` +0x110 | verified | the scene's actor argument is read as a u16 (ldrh [x1]) (disassembly) |
| main+0x3b91a8 | 0x911c43ff |  | likely | chain child that plays the creature-log / move-in event 3710 (from 0x3b8e90) (named in the confirm talk chain) |
| main+0x3b94fc | 0x97fb2e7e | main+0x3b91c0 +0x33c | verified | bl 0x284ef4 in the talk-end step, same chain; return 0x3b9500 (classification) |
| main+0x3bb740 | 0x97fb25ed | `Resident::AddFriendPoints` +0xe0 | verified | bl 0x284ef4 inside the friendship store: own continues to 0x3bb7a4 bl 0x281360 then loads with no null check (unloaded actor crashes); return 0x3bb744 (classification) |
| main+0x3bb83c | 0x360001e0 | `Resident::AddFriendPoints` +0x1dc | verified | visitor test inside the friendship store (0x376c4 true, 0x77ecb0 false -> return, no store) (read in the static code reading) |
| main+0x3bc114 | 0x97fb2378 | `Resident::AddThankPoints` +0xe0 | verified | bl 0x284ef4 inside the meter store (same gate; returns at 0x3bc170 on a visitor); return 0x3bc118 (classification) |
| main+0x3d6ff0 | 0x3d417121 | `Resident::RecalculateComfort` +0x8bc | verified | reads the desire weights of the species row (+0x59..+0x5c: display, eat, play, sleep, sum 100) (read in code) |
| main+0x45f544 | 0x911c43ff | `Creature::QueueNewHabitatOffer` +0x2a4 | verified | return address after the offer record is queued by 0x45d5a0 (read in the static code reading code) |
| main+0x4dbaf8 | 0x97f6a4ff | main+0x4db9f4 +0x104 | verified | bl 0x284ef4 in the talk option 'move in here' (slot 9); return 0x4dbafc (classification) |
| main+0x958418 | 0xaa1903e0 | `Creature::HabitatDetectionRecord` +0x20c | verified | member-side habitat detection reached in a member's own run (seen in a member's run) |
| main+0x959968 | 0x340005b3 | `Creature::ShowHabitatFromRecordList` +0xa8 | verified | return address after the 0x45f2a0 call in the record-list habitat path (call site read in the static code reading code) |


### Functions: Followers

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Follow::CanCreatureJoinPlayer` | main+0x16570 | likely | static code reading code read |
| `Player::AnyPlayerBusyTest` | main+0x267c4 | likely | read only to its calls |
| `Follow::ResidentLivesHere` | main+0x115fe4 | verified | read |
| `Follow::IsTownResident` | main+0x116114 | verified | read |
| `Follow::FollowOrReleaseCreature` | main+0x117b18 | verified | instructions 0x117b58..0x117bec |
| `Contents::ActFollowDAC` | main+0x12c940 | verified | instructions 0x12c960..0x12c974 |
| `Contents::ActJoinFollowerDB1` | main+0x12ca8c | verified | read in the code |
| `Contents::ActReleaseFollowerDED` | main+0x12cfb0 | verified | read in the code |
| `Contents::ActCharaJoinLeaveDF4` | main+0x12d09c | verified | instructions 0x12d170..0x12d268 |
| `Follow::FollowerOwnTest` | main+0x3af938 | verified | read |
| `Follow::OfferFollow` | main+0x3ba100 | likely | tail of 0x4d2f98 |
| `Follow::SetFollowFlag` | main+0x3f0ef0 | verified | static code reading code read |
| `Follow::JoinFollowerSlot` | main+0x404e34 | verified | instructions 0x404e3c..0x404e84 |
| `Follow::GateCallback4E` | main+0x49a380 | verified | Craft Anything read |
| `Follow::GateCallback50` | main+0x49b060 | verified | disassembly |
| `Follow::FollowerRefusalCallback54` | main+0x49bb60 | verified | static read |
| `Event::CbWalkWithMeAnswer` | main+0x4a4ec0 | likely | callback body read by an assistant pass |
| `Follow::MapTripCallback84` | main+0x4a59e0 | verified | Craft Anything read |
| `Follow::CanFollowerComeAlong` | main+0x4b1558 | verified | read branch by branch in the static code reading code |
| `Talk::TalkCond4e` | main+0x4d2f98 | likely | terms read in the static code reading; tail and the party-list-9 gate suggest the offer, text id not tied |
| `Follow::AnyFollowerIn170` | main+0x4da0e0 | verified | body read |
| `Follow::IsStoryFollowMarked` | main+0x4dc0f4 | likely | read |
| `Follow::CountSlotList` | main+0x4e4500 | verified | static code reading code read |
| `Follow::CountPartyFollowers` | main+0x4e7a40 | likely | call at 0x7b0cf8 |
| `Follow::HostHandleRequestPartyNpc` | main+0x5519bc | verified | disassembly |
| `Talk::StopFollowingTalk` | main+0x551b40 | verified | read |
| `Quest::CompletionEscortEnd` | main+0x617d98 | verified | static code reading lines read; used by request types 7 |
| `Follow::OnlinePartyTick` | main+0x656200 | verified | static code reading code read |
| `Follow::OfflineCarryArrival` | main+0x6571a0 | likely | disassembly |
| `Follow::InviteFollower` | main+0x657a20 | verified | static code reading code read (code listing) |
| `Follow::SpawnFollower` | main+0x658028 | verified | disassembly |
| `Follow::RemoveFromPartyList` | main+0x658560 | verified | static code reading code read |
| `Follow::AttachToPartyList` | main+0x6587e0 | verified | static code reading code read |
| `Follow::PartyAttachFollower` | main+0x659280 | verified | read in the code |
| `Follow::LeaveParty` | main+0x659588 | verified | read |
| `Follow::CanAttachLocalFollower` | main+0x6599c0 | verified | read in the code |
| `Follow::PartyReleaseLocal` | main+0x659bf8 | verified | instructions 0x659d08..0x659f2c |
| `Follow::RemoveFromStoryLists` | main+0x659d80 | verified | static code reading code read |
| `Follow::IsInAnySlotList` | main+0x659f40 | verified | static code reading code read |

### Globals: Followers

| Name | At | Sure | Evidence |
|---|---|---|---|
| `TalkGlobalFlags` | main+0x3565138 | guess | read in the 0x4e terms |

### Fields: Followers

| Name | At | Sure | Evidence |
|---|---|---|---|
| `FollowPart.leader_id` | +0x10 (2 bytes) | verified | party tick read |
| `FollowPart.invited_flag` | +0x1d (1 bytes) | verified | 0x657e34 |
| `FollowPart.follow_flag` | +0x1e (1 bytes) | verified | party tick read |
| `PartyManager.offline_invites` | +0x148 (40 bytes) | verified | attach functions |
| `PartyManager.story_followers` | +0x170 (40 bytes) | verified | attach/detach functions and getters |
| `PartyManager.all_followers` | +0x198 (40 bytes) | verified | getters 0x373f58 |
| `Save.follower_carry_table` | +0x7400f4 (100 bytes) | likely | 0xbcde4 and 0x6571a0 |

### Hook sites: Followers

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x2821f4 | 0xd503237f |  | guess | step after the per-creature terms of 0x4e, before the tail 0x3ba100 (named in the term table) |
| main+0x286d68 | 0xb0018fe8 |  | guess | per-creature term of talk condition 0x4e: needs 0 (listed in the term table, body not read) |
| main+0x286f18 | 0xd503237f |  | guess | per-creature term of talk condition 0x4e: needs 1 (listed in the term table, body not read) |
| main+0x28ebb0 | 0xd503237f |  | verified | local player's invite list: entry[own slot] online or via 0xb62e4, +0x148 offline; never +0x170/+0x198 (body read) |
| main+0x296474 | 0xd503237f |  | verified | spawn restore: re-attaches a creature as story follower when its follow row byte +0xa is set (read) |
| main+0x2a1dc0 | 0xd503237f |  | verified | invite leave helper: passes w4 = x2 & 1, w5 = x3 & 1 to 0x659588 (call at 0x2a1ea4); callers with x2 = x3 = 0 are trip filers 0xbd5a0, 0xbda20, 0xcfd00, AI/state classes 0x31bc10, 0x32b8ac, 0x349500, 0x37940c, 0x39af58 and the gate walk 0x7b0420 (static code reading) |
| main+0x2a1ea8 | 0xa9444ff4 |  | verified | return address of 0x659588 inside 0x2a1dc0; w4 = 0/1 tells scripted release (w4 = 1) from AI/trip leaves (w4 = 0, w5 = 0) and co-op style leaves (w5 = 1) (static code reading) |
| main+0x2a1ed4 | 0xf0018f09 |  | verified | returns the local player's actor id (*(PlayerMgr+0x30) + 0x27fe) as the follow leader for a mode-3 follow (instructions 0x2a1ee8..0x2a1f1c) |
| main+0x2a1f44 | 0xd503237f |  | verified | scripted follower release (content actions 0x1169c8..0x12d648, creature tick 0x2a0b40 at 0x2a0f54): calls 0x659bf8 only if the actor has a valid leader (vt+0x410 -> +0x35e0 +0x10, bit 11 clear, (id>>12)-1 <= 3) (static code reading code read) |
| main+0x2b5f68 | 0xf9400389 |  | likely | AI leave call (stays refused for an owned escort) (read) |
| main+0x2c6998 | 0xb0018de8 |  | verified | writes a creature's Wandering record R+0x779028+chara*0x40: min cell +0xa..+0xe, max cell +0x10..+0x14, flag +8 = 1 (a wander area box, not a walk-to) (asm) |
| main+0x2d90c0 | 0xd503237f |  | verified | the player is down: every follower of that player leaves (via 0x2d9258); no-op on list 9 (read) |
| main+0x2d9258 | 0xf94002e0 |  | verified | down-leave call in 0x2d90c0 (read) |
| main+0x2df220 | 0xd503237f |  | verified | Part Ways (hold of the follow key; player slot +0x220, action 0x2f): releases each follower in radius via 0x659588(.., w4=1, w5=0) (code and text verified; the state row carrying 0x2f unknown) |
| main+0x2df514 | 0x17ffff93 |  | verified | return address of the Part Ways call to 0x659588 (read) |
| main+0x49abd0 | 0x36000480 |  | guess | departure row (follower handling at a departure) (never reached in the five logs) |
| main+0x49b584 | 0x360003e0 |  | guess | departure row (follower handling at a departure) (never reached in the five logs) |
| main+0x547ab8 | 0x2a0003f6 |  | likely | the only call site of the RequestPartyNPC host handler 0x5519bc (entry hook note) |
| main+0x551b3c | 0x17ffffb0 | `Follow::HostHandleRequestPartyNpc` +0x180 | likely | return address after 0x659588 in the host's leave arm of RequestPartyNPC (host path) (party watcher traces) |
| main+0x551e60 | 0x17ffffd0 |  | verified | talk stop-following leave call (read) |
| main+0x617e94 | 0xf9400313 | `Quest::CompletionEscortEnd` +0xfc | verified | return address of the escort-end call to 0x659588 in completion piece #8 (static code reading lines 56-64 of 0x617d98) |
| main+0x65936c | 0x97f8035d |  | verified | return address of 0x659588 inside 0x659280 (story attach) seen as the solo party NPC source at about 24 s of each session (log) |
| main+0x7b0690 | 0xf00169e8 |  | verified | gate walk 0x7b09a0..0x7b0b2c after 0x7b0c50 == 0: first invite follower with data id != 0x2c, resident (online) or can-come (offline) test; one + visitor releases residents silently, one + host queues event 0xe5f (body read) |
| main+0x7b09d4 | 0x36000280 | main+0x7b0690 +0x344 | verified | party row: writes the can-come answer; in a session it writes 1 over 0x4b1558's answer so event 0xe5f never plays and the follower is dropped silently (static read; first-change log line seen with 0x1 vs the game's 0x0) |
| main+0x7b0a14 | 0x3607fd80 | main+0x7b0690 +0x384 | likely | second party-row site of the gate walk (changes logged once) (first-change line seen) |


### Functions: Audio

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Audio::HandleBgmRequest` | main+0xe37e4 | likely | switch on request kind byte; call shapes read statically |
| `Audio::GetBgmCueHash` | main+0xe3ed8 | verified | code read plus the cue name list in the data table |
| `Audio::PlaySfxById` | main+0xe4268 | likely | seen as the target of the sound-effect call |
| `Audio::SetTrolleySpeedRtpc` | main+0xe9528 | likely | string TrolleySpeedRTPC hashed in this function |
| `Audio::SetBgmVolume` | main+0xebd7c | verified | called by the Options sliders and at boot; siblings 0xebdfc (SFX) and 0xebe7c (voice) |
| `Audio::SetSfxVolume` | main+0xebdfc | verified | sibling of 0xebd7c |
| `Audio::SetVoiceVolume` | main+0xebe7c | verified | sibling of 0xebd7c |
| `Audio::GetFieldBgmForStage` | main+0xf6b40 | verified | reads the per-stage byte at save root +0x4a36e0 + stage |
| `Audio::PushBgmRequest` | main+0xf9100 | likely | writes the ring entry at index & 0x1f; static |
| `Script::EffectPlayBgm` | main+0x1222d4 | verified | quest close ran effect 0x07 [7f 1 0]; handler read |
| `Contents::ActBgm8ca` | main+0x12bb44 | verified | read in the code |
| `Audio::WriteCdPlaylistSlot` | main+0x3f96a0 | verified | static read of the writer |
| `Audio::InitSwimLoopCueTable` | main+0x3f9f48 | verified | the only SE cue strings in the main module |
| `Audio::GetEngineSystemRoot` | main+0x69ed60 | verified | called at the start of each sound access; static read |
| `Audio::PathHash` | main+0x6aad40 | verified | listing |
| `Audio::GuestAudioCallback` | main+0x1133f00 | verified | 0x1133f28..0x1134000 |

### Globals: Audio

| Name | At | Sure | Evidence |
|---|---|---|---|
| `SoundEmitterTable` | main+0x35619a8 | likely | RTPC call sites load the handle from here |
| `BgmManager` | main+0x35619e0 | likely | layout from the push and handle functions |
| `EngineSystemRoot` | main+0x35aebf0 | likely | read in 0x69ed60 and 0xebd7c |

### Fields: Audio

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Save.contents_bgm` | +0x4a36e0 (1 bytes) | verified | serializer field read statically |

### Hook sites: Audio

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0xf9774 | 0xd503237f |  | verified | PlayContentsBgm(player, track id, 0): writes m_contentsBGM at save root +0x4a36e0 + stage (called by the effect 0x07 handler 0x1222d4) |
| main+0x2307c0 | 0xd503237f |  | likely | per-frame sound update; runs the BGM requests through 0xe37e4 (callees 0xe2efc, 0xe3020, 0xe3414, 0xf740c) (call list read statically) |


### Functions: Rendering

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Render::PushCharacterAnimParamsThenUpdate` | main+0x6a10b0 | likely | seen on the crash stack and in the listing |
| `Render::PushCharacterAnimParams` | main+0x6a10e0 | likely | static code reading listing read; crashes in it came from a stale controller pointer after a remote player's model rebuild |
| `Render::CullEntity` | main+0x745e40 | verified | entity from manager+0x1a610+idx*8; matrix rows tested against camera block; draw list walked at entity+0xd0; seen as top of a CPU sampler |
| `Render::GameFrameWait` | main+0x89def8 | verified | zone name and period read |
| `Render::CullEntity_BoundsTest` | main+0x8bd760 | verified | called from the same per-entity loop as 0x745e40; seen in a CPU sampler |
| `Render::LatchTwoPlayerRender` | main+0x8c9d78 | verified | 0x8c9d90..0x8c9da4 |
| `Render::PopulateSceneTargets` | main+0x8cb120 | verified | 0x8cb21c..0x8cb418 |
| `Render::PassCallback` | main+0x91f14c | verified | 0x91f168..0x91f308 |
| `Render::HudEffectAfterAlpha` | main+0x91fe38 | verified | 0x91fe38..0x91fe90 |
| `Render::PlayerHighlightLists` | main+0x9328e0 | verified | checked and ruled out as a per-player-network table |
| `Render::FadeOut` | main+0x99ddc0 | likely | seen as the fade-out origin |
| `Render::CaptureColorTarget` | main+0x10f57b8 | verified | 0x10f57b8..0x10f5840 |
| `Render::RestoreFromCapture` | main+0x10f5854 | verified | 0x10f5854..0x10f5890, 0x10f5a8c..0x10f5d50 |
| `Render::ClearCaptureTargets` | main+0x10f5e84 | verified | 0x10f5e84..0x10f5fcc |
| `Render::ClearViewSlots` | main+0x10f92ac | verified | static |
| `Render::RendererInit` | main+0x10fa640 | verified | 0x10fa754..0x10fa75c |
| `Render::PrepareViewSlot` | main+0x10fbfbc | verified | 0xbfc254..0xbfc268; 0x10fbfbc..0x10fc068 |
| `Render::GuestPresentFrame` | main+0x1133b98 | verified | 0x1133bf8..0x1133cd8, 0x1133e04..0x1133e90 |
| `Render::GuestVideoDispatch` | main+0x1133ec0 | verified | 0x1133ed0; 0x17a22c8 |
| `Render::PresentWindow` | main+0x114add0 | verified | 0x114ad4c..0x114aeec |
| `Render::PresentStep` | main+0x17a220c | verified | 0x17a223c..0x17a22d0 |
| `Render::CreateWindowWrapper` | main+0x17a8670 | verified | 0x1133660..0x11336e0; 0x17a86b4..0x17a87ec |
| `Render::EnginePresent` | main+0x2565b18 | verified | 0x2565b18..0x2565b78 |
| `Render::WalkRenderGraph` | main+0x256b840 | verified | 0x256b880..0x256b8f0 |
| `Render::RunBothViewGraphs` | main+0x25707c0 | verified | vtable 0x346d8a0 slot +0x10; 0x257099c..0x25709ec |

### Globals: Rendering

| Name | At | Sure | Evidence |
|---|---|---|---|
| `RenderSceneNodeVtable` | main+0x346d8a0 | verified | vtable slot of the dispatcher |
| `CharacterModelTableGot` | main+0x3483e08 | likely | static code reading reads of 0x6a10e0 (another note says 0x3561750 for the same GOT: one of the two is off by 0x18) |
| `RendererPtr` | main+0x3561758 | verified | used by the view and output helpers (0x10fbfbc, 0x10f57b8) |
| `ResolutionMgrPtr` | main+0x35618d0 | verified | read by 0x22cd20 and 0x22d1e0 |

### Fields: Rendering

| Name | At | Sure | Evidence |
|---|---|---|---|
| `GameShareState.native_handle` | +0xc0 (8 bytes) | verified | 0x1133660..0x11336e0 |
| `GameShareState.guest_window` | +0xc8 (8 bytes) | verified | made by factory 0x17a8670 |
| `GameShareState.texture_views` | +0xd0 (24 bytes) | verified | 0x114b560 |
| `GameShareState.texture_wrappers` | +0xe8 (24 bytes) | verified | 0x114b600; copy at 0x1133e40 |
| `GameShareState.guest_queue` | +0x150 (8 bytes) | verified | used by the guest submit |
| `GameShareState.present_counter` | +0x268 (4 bytes) | verified | guest present step |
| `GameShareState.acquired_index` | +0x26c (4 bytes) | verified | copy at 0x1133d24 |
| `Renderer.capture_host` | +0x4990 (8 bytes) | verified | 0x10f44d8..0x10f4554 |
| `Renderer.capture_guest` | +0x4998 (8 bytes) | verified | 0x10f44d8..0x10f4554 |
| `Renderer.capture_clear_flag` | +0x49a0 (1 bytes) | verified | 0x1132fb4..0x1132fcc |
| `Renderer.view_scale` | +0x5410 (16 bytes) | verified | 0x22d1e0 |
| `Renderer.slot_published` | +0x278a0 (1 bytes) | likely | 0x91f14c |
| `ResolutionMgr.records` | +0x10 (56 bytes) | verified | 0x22cf40..0x22d060 |
| `ResolutionMgr.adaptive_level` | +0x88 (4 bytes) | verified | 0x22cd20 |
| `TwoPlayerSwitch.render_latch` | +0x233 (1 bytes) | verified | read by the HdrOut_End branch |

### Hook sites: Rendering

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x22cd20 | 0xd503237f |  | verified | adaptive resolution update: slot 0 uses the level at D+0x88; the second iteration forces slot 1 to level 10 (1280x720) at 0x22d138 (0x22cf40..0x22d19c) |
| main+0x22d138 | 0x39000278 | main+0x22cd20 +0x418 | verified | assigns slot 1's resolution level (10 = 1280x720) (byte store at 0x22d138) |
| main+0x22d1e0 | 0xd503237f |  | verified | (D) copies one or two size records and writes two floats per view at R+0x5410+slot*8 (current/max height, level-table/max height) (0x22d1e0..0x22d320) |


### Functions: Data tables

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Save::RankFromCount` | main+0x1147c0 | guess | loop read; 'rank' is a guess |
| `Tables::TableNestedGetRow` | main+0xa343b4 | verified | static plus live; 1100 action rows and 61 ability rows exported |
| `Tables::TableListLoader` | main+0xa34440 | verified | listing |
| `Tables::FillTableRegistry` | main+0xa34740 | verified | listing |
| `Tables::LookupAbilityQuestMap` | main+0xa58c00 | likely | named reader of the map |
| `Tables::FindConversationRow` | main+0xa59bc0 | likely | used with the conversation-row byte |
| `Tables::TableWrapperGetNested` | main+0xae9d9c | verified | static plus live binding |
| `Tables::InitTableFactory` | main+0xb9a2a0 | verified | store scan |

### Globals: Data tables

| Name | At | Sure | Evidence |
|---|---|---|---|
| `TripKindJumpTable` | main+0x28059fe | guess | referenced by 0xbcde0 |
| `HostRequestDispatchTable` | main+0x2806f7f | verified | read in 0x216860 |
| `MemberReplyJumpTable` | main+0x2806fb0 | verified | image read |
| `AbilityTierTable` | main+0x280805c | verified | read from the image; 0x10c33c asks 0x113f10 about table[0..2] and sets table[tier] |
| `TravelPollPhaseTable` | main+0x280a733 | verified | read in 0x581af4 |
| `TravelPollTallyJumpTable` | main+0x280a737 | verified | read in 0x5824a0 |
| `DowsingKindTable` | main+0x2814f40 | verified | read in 0x94be38 |
| `DowsingSpeechTable` | main+0x2814f7c | verified | read in 0x94d004 |
| `MayUsePredicateTable` | main+0x325f3c8 | likely | image read |
| `HandlerTable3281750` | main+0x3281750 | verified | indexed call site |
| `TableListClassVtableBase` | main+0x328afc0 | verified | pointer table listing |
| `TuningParamsGot` | main+0x3483ab8 | verified | static read |
| `BlockCategoryTable` | main+0x3483c40 | likely | read |
| `CharacterRowTable` | main+0x3484008 | likely | static code reading reads of 0x6a10e0 |
| `TableFactoryGot` | main+0x34884b0 | verified | static read |
| `HandlerTable34c0008` | main+0x34c0008 | guess | indexed call sites; count of the run-on kind is a guess |
| `HandlerTable34c3338` | main+0x34c3338 | verified | indexed call sites |
| `HandlerTable34c33f8` | main+0x34c33f8 | verified | indexed call site |
| `DowsingCandidateList` | main+0x35616e0 | verified | read in 0x94be38 |
| `TableMgr` | main+0x35618f0 | verified | same lookup shape in about 20 functions |
| `HabitatGroupTally` | main+0x3565860 | verified | 0x6166d8 body and rescan 0x651400 |
| `TableFactory` | main+0x35afd98 | verified | 2744 stores found |
| `StageTableDefaultRow` | main+0x35b6c6c | verified | census scan signature |

### Fields: Data tables

| Name | At | Sure | Evidence |
|---|---|---|---|
| `TableMgr.version` | +0x2b70 (4 bytes) | verified | reader pattern in 969 slots |

### Hook sites: Data tables

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0xa45c70 | 0xf00151f7 |  | likely | builds the quest -> ability map from table 949 row +0 (stored at table manager +0x6eb0, read by 0xa58c00) (builder named in the notes; mid-function per address check) |


### Functions: Other

| Name | At | Sure | Evidence |
|---|---|---|---|
| `Player::IsFeatureUnlocked` | main+0x377cc | verified | called with many ids; jump id not pinned |
| `Misc::SmallHelperC` | main+0x8f870 | verified | call graph |
| `Travel::TripRequestRecordStep` | main+0xbaf54 | verified | static code reading |
| `Travel::TripRequestAct` | main+0xbcde0 | verified | static code reading |
| `Action::ClearReservations` | main+0xbf2b4 | verified | 0xbf2b4 |
| `Action::ObjectReservation` | main+0xbf39c | verified | 0xbf2b4 clears both record sets |
| `Item::IsAddOnOwnedHere` | main+0x1154a0 | verified | static code reading code read |
| `Item::ConstructAddOnManager` | main+0x13b358 | verified | static code reading code read |
| `Item::InitAddOnEntries` | main+0x13b3d4 | verified | static code reading code read |
| `Item::RefreshAddOns` | main+0x13b680 | verified | static code reading code read |
| `Action::ActionPickup` | main+0x31347c | verified | 0x3137c0..0x3137fc, 0x313a20..0x313a4c |
| `Action::InteractionTick` | main+0x475e40 | verified | 0x475e5c..0x475fb4; count from 0x83af0 |
| `Event::CbIslandTravelGate` | main+0x4a5828 | likely | callback body read by an assistant pass |
| `Session::IsAddOnOwnedForSession` | main+0x538148 | verified | static code reading code read |
| `Gimmick::HandleSyncGimmickParam` | main+0x54d7e4 | verified | read in the static code reading code |
| `Story::SetTutorialHistory` | main+0x5d1620 | verified | callers read in the static code reading code |
| `Misc::RecursiveHelper` | main+0x66aff0 | verified | call graph |
| `Gimmick::CompleteBuildingClass2` | main+0x85ec8c | verified | read in the static code reading code; who calls vt+0x4b8 was not settled |
| `Gimmick::ApplyBuildState` | main+0x862ee0 | verified | read in the static code reading code; state 0xc always reaches the commit at 0x86322c on the host for another sender |
| `Gimmick::CompleteBuildingStep` | main+0x863d48 | verified | read in the static code reading code; called by script command 0x4e (0x43e7d8) |
| `Env::IsAppFrameSuspended` | main+0x87ced0 | likely | gate read at the top of 0xbfbf2c |
| `Env::MainFrameFunction` | main+0x89df20 | verified | listing |
| `Item::IsAddOnUsableInWorld` | main+0xabbf08 | verified | static code reading |
| `Env::AppFrame` | main+0xbfbf2c | verified | static code reading and listing |
| `Env::FrameStep` | main+0xbfc404 | verified | listing |
| `Ui::MapPageMayGo` | main+0xfbacd0 | verified | body read |
| `Ui::MapPageRefusalNotice` | main+0xfbaea0 | verified | body read |
| `Ui::MapPageRowSelectable` | main+0xfc6c38 | verified | body read |
| `Misc::GuestFree` | main+0x1121b18 | verified | ctors |
| `Misc::GuestAlloc` | main+0x1121ee8 | verified | ctors |
| `Misc::NoOpReturnZero` | main+0x112fdc8 | verified | static code reading code listing read |
| `GameShare::ShareStateMachine` | main+0x1132f60 | verified | state handlers and jump table read |
| `Travel::CreateSequence` | main+0x113b314 | verified | listing |
| `Travel::FileSequenceWithParam` | main+0x113b490 | verified | static code reading |
| `Travel::TripManagerTick` | main+0x113b4dc | verified | static code reading |
| `Misc::AllocThisSize` | main+0x1178c34 | likely | allocator detection |
| `Misc::AllocWithFn` | main+0x1372ea0 | likely | allocator detection (10+ vtable stores into the result) |
| `Misc::PlacementNew` | main+0x177087c | likely | allocator detection |
| `Misc::AllocSize` | main+0x2045994 | likely | allocator detection |
| `Misc::OperatorNew` | main+0x27460a0 | likely | import table |

### Globals: Other

| Name | At | Sure | Evidence |
|---|---|---|---|
| `BootSequenceVtable` | main+0x322eec8 | verified | allocator mode 0 picks this ctor |
| `LoadSequenceVtable` | main+0x322ef08 | verified | image words |
| `SyncGimmickParamVtable` | main+0x3256180 | likely | message table row and vtable lookup |
| `AllocFnPointerSlot` | main+0x34c4118 | likely | static read |
| `AddOnManager` | main+0x3561790 | verified | ctor and init read |

### Fields: Other

| Name | At | Sure | Evidence |
|---|---|---|---|
| `AddOnEntry.owned` | +0x18 (4 bytes) | verified | 0x1154a0 |
| `AddOnManager.entries` | +0x10 (8 bytes) | verified | ctor |
| `AddOnManager.capacity` | +0x18 (2 bytes) | verified | ctor |
| `AddOnManager.count` | +0x1a (2 bytes) | verified | ctor |
| `AddOnManager.refresh_flag` | +0x20 (4 bytes) | verified | refresh read |
| `GameMgr.game_state` | +0x84828 (4 bytes) | verified | live peek |

### Hook sites: Other

| At | Word | In | Sure | What |
|---|---|---|---|---|
| main+0x230b00 | 0xd503237f |  | verified | game frame: first calls the net update 0x531aa4(dt) (at 0x230b50 / 0x230dd4), in session (GM+0x90 bit 0) also waits on *(main+0x3483de0)+0x218, clears the 0x4e8-byte send object *(main+0x3483d98) and kicks the send job *(main+0x3483de0)+0x208 when obj+0x4ca != 0; then switch on GM+0x84828: states 1..0x10 boot steps, 0x11 = simulation 0x231890 (static code reading) |
| main+0x231890 | 0xd503237f |  | verified | game simulation frame (game state 0x11): waits the worker job (0x2318d0 0x112f9ac), pad/player input 0x231998 0x1125680, trip manager tick 0x2319ac 0x113b4dc, 0x2319cc 0x52f9cc (vec3 copy), 0x2319e4 0x4f1304 (15 s countdown on *(main+0x3561a28)+0x10), 0x2319f8 0xa7a80, GM frame 0x231a04 0xb80c0, 0x231a1c 0x10fbbe0, 0x231a2c 0x1fd6a8, 0x231a3c 0x737c20, 0x231a54 0x249780, camera 0x231a6c 0x83b40, 0x231a78 0x10fbefc... |
| main+0x243820 | 0xd503237f |  | verified | (record at sp+8: +0 u16 id, +0x2f4 flag, +0x2f8 mode, +0x2fc stage, +0x650 callback); queued by 0x45d5a0(*(0x3483eb0), player, &record) (layout read) |
| main+0x49be44 | 0x940c53cf | `Follow::FollowerRefusalCallback54` +0x2e4 | verified | point where callback 0x54 tail-enters the gate entry 0x7b0d80 (static read) |
| main+0x86322c | 0xd63f0100 | `Gimmick::ApplyBuildState` +0x34c | verified | the SetBuildState call (vt+0x778) in the state commit; for a member's state 0xc x28 holds the building type and x2 the sender index (read in full in the static code reading code) |
| main+0xbfc4fc | 0xf0014436 | `Env::FrameStep` +0xf8 | verified | point inside the frame step that runs every frame after the app frame (listing) |
