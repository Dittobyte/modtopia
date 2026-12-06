---
title: Using mappings
parent: Mappings
nav_order: 2
---

# Using mappings

Start with a name in the [reference](mappings-reference.html), check the supported game version, and read its evidence in
[`mappings/NOTES.md`](https://github.com/Dittobyte/modtopia/blob/main/mappings/NOTES.md). The added names below are available in 2.0.1.
Use the [MDK](getting-started.html) to build these examples. They use the public mod API; a guest address must always go through `mem_read`
or `mem_write`.

## Observe a named function

This mod counts calls to the follow-camera placement function. Add these fields to the MDK's `mod.toml`, replacing its identity and game list:

```toml
id = "follow_camera_counter"
name = "Follow Camera Counter"
version = "0.1.0"
game = ["2.0.1"]
affects = "visual"

[[hooks."2.0.1"]]
name = "follow_camera"
target = "Camera::PlaceFollowCamera"
kind = "observe"
```

Replace the template's C source with:

```c
#include <modtopia/modtopia.h>
#include <stdatomic.h>

MT_DECLARE_MOD()

static _Atomic uint64_t follow_calls;

static int on_follow_camera(MtHookCtx *ctx, void *user) {
    (void)ctx;
    (void)user;
    atomic_fetch_add(&follow_calls, 1);
    return MT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    return host->hook(mod, "follow_camera", on_follow_camera, NULL);
}
```

The hook's `name` connects the manifest to `host->hook`. Its `target` selects the mapping. The host checks the mapped entry word;
you do not copy an address or word into this named entry hook. An `observe` handler returns `MT_CONTINUE` and cannot change registers.
The counter measures calls, which can differ from presented frames or the number of players.

Use `take_over` when the handler must change registers or memory, or `replace` for a function replacement. See
[hook kinds](guides/hooks.html) and the [API](api.html) for their return rules.

## Follow a global and read a field

`PlayerMgr` resolves to the address holding the manager pointer. In 2.0.1, `PlayerMgr.player_actors` starts at manager + `0x30`;
its first pointer is the local player. `Player.position` is a 16-byte vector at player + `0x20c0`.

Call this helper from a game-thread callback, such as `FrameStart`:

```c
static int read_local_position(const MtHost *host, MtMod *mod, float out[4]) {
    uint64_t slot = host->resolve(mod, "PlayerMgr");
    uint64_t manager = 0, player = 0;
    if (!slot) return MT_ERR_UNKNOWN;
    if (host->mem_read(slot, &manager, sizeof manager) != MT_OK || !manager)
        return MT_ERR_STATE;
    if (host->mem_read(manager + 0x30, &player, sizeof player) != MT_OK || !player)
        return MT_ERR_STATE;
    return host->mem_read(player + 0x20c0, out, 4 * sizeof(float));
}
```

Use the first three floats as X, Y and Z. Managers or actors can be absent at the title or while an area changes. Read the current pointers
when using them rather than keeping an actor address across loads. The other actor slots may hold a second local player or remote players.

Field names document offsets and sizes. `host->resolve(mod, "Player.position")` returns zero: the API resolves functions, globals and module
addresses, not fields. Keep offsets tied to the version you support. A global that names a table can be read directly; a GOT slot can add
another level of indirection. The reference describes each one.

## Use an internal hook site

Internal instructions are listed separately in the evidence notes. For example, 2.0.1 has a checked site at `Shop::IsAreaOpen + 0x18`:

```toml
[[hooks."2.0.1"]]
name = "shop_area_check"
target = "Shop::IsAreaOpen"
offset = 0x18
word = 0x97e819bf
kind = "observe"
```

Register a callback under `shop_area_check`, just as for the entry hook above. An offset hook needs the word at that instruction, rather than
the function's entry word. Read the site's register context in the notes; entry arguments may already have changed. `replace` hooks belong
at function entries. A prologue instruction inside a function is not a separate function entry.

## Observe a building reaching completion

`Home::SetBuildState` takes `(building_obj, state, sender, leave_screen)`. State `9` means construction is finished and waiting for confirmation; `0xc` is completed (entered via `Gimmick::CompleteBuildingStep`). Read arguments with `host->reg_get` and fields like `BuildingObject.build_state` (`+0x51`) and `BuildingObject.facility_slot` (`+0x59`) with `host->mem_read`:

```toml
[[hooks."2.0.1"]]
name = "set_build_state"
target = "Home::SetBuildState"
kind = "observe"
```

```c
static const MtHost *g_host;
static MtMod *g_mod;

static int on_set_build_state(MtHookCtx *ctx, void *user) {
    (void)user;
    uint64_t obj = g_host->reg_get(ctx, 0);
    uint8_t next_state = (uint8_t)g_host->reg_get(ctx, 1);
    uint8_t prev_state = 0, slot = 0xff;
    if (!obj) return MT_CONTINUE;
    if (g_host->mem_read(obj + 0x51, &prev_state, 1) != MT_OK) return MT_CONTINUE;
    g_host->mem_read(obj + 0x59, &slot, 1);
    if (prev_state != next_state && (next_state == 9 || next_state == 0xc)) {
        g_host->log(g_mod, MT_LOG_INFO,
                    next_state == 9 ? "building ready to confirm" : "building completed");
    }
    return MT_CONTINUE;
}
```

## Watch resident service job completions

`Talk::OnServiceJobFinish` runs when a resident finishes a service job and posts the `0x1c6` take-item balloon:

```toml
[[hooks."2.0.1"]]
name = "service_job_finish"
target = "Talk::OnServiceJobFinish"
kind = "observe"
```

```c
static int on_service_job_finish(MtHookCtx *ctx, void *user) {
    (void)ctx;
    (void)user;
    atomic_fetch_add(&jobs_finished, 1);
    return MT_CONTINUE;
}
```

Pair this with `Talk::GetJobMadeCount` / `Talk::GetJobTakenCount` or read the job owner user id (`+0x23` in the service record resolved by `Talk::GetJobUser`) when checking per-resident job progress.

## Read character save tables through `SaveRoot`

`SaveRoot` resolves to the address holding the save root pointer. From that pointer, offsets such as `Save.cd_playlist_cmn` (`+0x240570 + chara * 0x20`, with 5 track slots `{u8 dummy, nowTrack, eCD, bPlaying}` at `+8 + slot * 4`) and `Save.honey_item_history` (`+0x73b1ca`, `{uint16_t species, uint16_t option[4]}`) can be read with `host->mem_read`:

```c
static int read_honey_history(const MtHost *host, MtMod *mod, uint16_t out[5]) {
    uint64_t slot = host->resolve(mod, "SaveRoot");
    uint64_t save_root = 0;
    if (!slot) return MT_ERR_UNKNOWN;
    if (host->mem_read(slot, &save_root, sizeof save_root) != MT_OK || !save_root)
        return MT_ERR_STATE;
    return host->mem_read(save_root + 0x73b1ca, out, 5 * sizeof(uint16_t));
}
```

`SaveRoot` is null before a save is loaded (at the title screen or during transitions), so always check `save_root != 0` before reading a field offset.

## Confidence, versions and corrections

| Tag | How to read it |
|---|---|
| verified | The role was checked in code or observed at runtime. Read the evidence for its scope. |
| likely | The role is supported by a clear site or pattern, with an interpretation still to confirm. |
| guess | The role is an inference. Do not treat it as a settled contract. |

An instruction word checks the code at a location. It does not prove a guessed meaning, an argument type or an object's lifetime.
For example, `Player::GetNetSlot` returns a network-slot byte; older position-writer claims are superseded. The model-change sites
`0x2f2058` and `0x2fc918` remain likely and are documented as internal sites, rather than named network snapshot functions.

Only declare versions your mod supports. A name missing from another version's file does not acquire the 2.0.1 address there. Missing
hook targets prevent that hook declaration from loading; a missing runtime `resolve` returns zero, which the mod must handle. For names
present in both versions, declare a hook table for each version with the same local hook name.

## Keep the reference current

When adding or correcting a mapping, update its evidence and regenerate the Pages catalog:

```text
python scripts/mappings_reference.py
python scripts/mappings_reference.py --check
```

Commit the TOML, evidence, generated index and files under `docs/mappings/` together. The generator keeps each system's functions,
globals and fields on one topic page, and checks for obsolete generated pages. Put usage guidance on this page. Keep existing published names and values;
mark a mistaken meaning as superseded in the notes and explain the replacement. See [contributing a name](mappings.html#adding-a-name).
