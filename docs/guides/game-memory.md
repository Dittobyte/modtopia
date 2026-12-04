---
title: Game memory
parent: Guides
nav_order: 4
---

# Game memory

A mod reaches the game's memory by guest address, never by raw pointer. A guest address is not the same native address on every host.

```c
uint64_t mgr_ptr = host->resolve(mod, "GameMgr");   /* the address of a mapped pointer (0 if unknown) */
uint64_t mgr = 0;
host->mem_read(mgr_ptr, &mgr, sizeof mgr);          /* follow it */
uint8_t stage = 0;
host->mem_read(mgr + 0x18, &stage, 1);              /* a field of the game manager */
```

- `host->resolve` takes a mapped name or `"main+0x1234"`. See [Mappings](../mappings.html) for the names and what they hold.
- `mem_read` and `mem_write` return `MT_OK`, or `MT_ERR_FAULT` for an address that is not mapped. Always check.
- `host->module_base("main")` gives a module's base address.
- Memory of your own, for a text or a structure to pass to a game function: `host->guest_alloc(mod, n)`. It is zeroed and lasts until the game
  ends. There is no free, so ask once.
- Calling a game function: fill an `MtCall` (`x[0]..x[7]`, `v[0]..v[7]`) and `host->call_guest(addr, &call)`. Only on a game thread: inside a
  hook, or in an event the game's thread posts.

The example [hook-kinds](https://github.com/Dittobyte/modtopia/tree/main/examples/hook-kinds) reads the game this way.
