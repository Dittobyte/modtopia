---
title: Hooks
parent: Guides
nav_order: 3
---

# Hooks

A hook runs your code at a place in the game. You declare the place in `mod.toml`, and ask for it by name in code.

## The three kinds

| Kind | What your handler can do |
|---|---|
| `observe` | Look. The game carries on unchanged. Register writes are refused |
| `take_over` | Change registers or memory and return `MT_CONTINUE` (the game carries on with your changes), or return `MT_HANDLED` (the function returns at once) |
| `replace` | At a function's entry: `MT_HANDLED` means your function ran instead; `MT_CONTINUE` lets the game's own run. `call_original` runs the game's function from inside your handler |

Several mods may share a point and run in load order. Only one mod may `replace` a function.

## Declare and use one

```toml
[[hooks."2.0.1"]]
name = "projection"
target = "Camera::BuildProjection"   # a mapped name; see Mappings
kind = "take_over"
```

```c
static int on_projection(MtHookCtx *ctx, void *user) {
    const MtHost *h = (const MtHost *)user;
    float fov = mt_vreg_f32(h, ctx, 0);       /* the game's value, in v0 */
    mt_vreg_set_f32(h, ctx, 0, fov * 1.2f);   /* a wider view */
    return MT_CONTINUE;
}

MT_EXPORT int mod_init(const MtHost *host, MtMod *mod) {
    return host->hook(mod, "projection", on_projection, (void *)host);
}
```

Registers: `reg_get` and `reg_set` for `x0` to `x30` (`MT_REG_X0`...), `vreg_get` and `vreg_set` for the 16-byte vector registers.

## Where the place comes from

- A mapped name, such as `Camera::BuildProjection`: see [Mappings](../mappings.html). The name's entry gives the address and the expected
  instruction word.
- Or a module and an offset, `target = "main+0x1e22608"`, with `word`, the instruction expected there. A wrong word turns the mod off instead
  of patching the wrong code.
- Give each game version its own `[[hooks."<version>"]]` set with the same point names. Your code stays the same.

Finding a new place means reading the game's code in your own dump. Prefer mapped names, and add the ones you find: [Mappings](../mappings.html).

Adding or changing hook points makes the player's launcher rebuild the part of the game they touch before the next start. Changing only your
code does not.

The examples [field-of-view](https://github.com/Dittobyte/modtopia/tree/main/examples/field-of-view) and
[hook-kinds](https://github.com/Dittobyte/modtopia/tree/main/examples/hook-kinds) show each kind.
