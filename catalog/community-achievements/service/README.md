# The counting service

What the Community Achievements mod talks to when sharing is on: a Cloudflare Worker (`worker.js`) with a D1 database (`schema.sql`).

It keeps a random player id, the day of its first report, the achievement ids it reported with the day, and the counts made from them.
It keeps no address, no name, and nothing from a save. `worker.js` is all of it. Cloudflare's rate limiter (the `LIMITER` binding in
`wrangler.toml`) allows 6 reports a minute from one address; it counts for that minute and the service stores nothing of it.

## Try it on your PC

    node test_worker.mjs          # its tests (an in-memory database)
    node serve.mjs 8791 40        # the service on http://localhost:8791 with 40 made-up players

## Deploy (once, by whoever runs it)

    npx wrangler login
    npx wrangler d1 create community-achievements      # copy wrangler.toml to wrangler.local.toml and put the database_id it prints there
    npx wrangler d1 execute community-achievements --remote --file schema.sql -c wrangler.local.toml
    npx wrangler deploy -c wrangler.local.toml

The mod's `mod.toml` names the address it is served at (`network = [...]`), and `SERVICE` in `src/mod.c` is the same address. The ids
in `worker.js` must be the mod's (`test_worker.mjs` checks it).
