---
title: Events
parent: Guides
nav_order: 1
---

# Events

An event says that something happened. Your mod subscribes to the ones it cares about, in `mod_init`.

Core events:

| Event | When | Data |
|---|---|---|
| `FrameStart` | each game frame | `MtFrameData` |
| `SaveLoaded`, `SaveWritten` | a save was loaded or written | `MtSaveData` |
| `AreaEntered` | the player entered an area | `MtAreaData` |
| `PointerClick` (API 0.9) | a pointer button went down or up; cancellable | `MtPointerData` |
| `LinkPlayStarted`, `LinkPlayEnded` (API 0.11) | a Link Play session opened or closed | none |

Your own events are named `<mod id>:<name>`, and other mods can subscribe to them.

```c
static int on_area(MtMod *mod, const MtEvent *ev, void *user) {
    const MtAreaData *a = (const MtAreaData *)ev->data;
    mt_logf((const MtHost *)user, mod, MT_LOG_INFO, "entered area %d", a->area);
    return MT_EVENT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    return host->subscribe(mod, "AreaEntered", MT_PRIORITY_NORMAL, on_area, (void *)host);
}
```

- Handlers run highest priority first (`MT_PRIORITY_HIGHEST` is 200, `MT_PRIORITY_LOWEST` is 0).
- A cancellable event stops at the first handler that returns `MT_CANCEL`. Use it for a click that is yours.
- Handlers run on the thread that posted the event. Keep them short and never block.
- To post your own: `host->post(mod, "my_mod:done", &data, sizeof data, 0)`.

The example [hello-events](https://github.com/Dittobyte/modtopia/tree/main/examples/hello-events) uses all of them.
