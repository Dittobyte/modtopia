// The counting service of the Community Achievements mod (a Cloudflare Worker with a D1 database, schema.sql): how many players have
// earned each achievement. It keeps a random player id, the day it first reported, the achievement ids it reported, and counts.
// Nothing else is kept: no address, no name, nothing from a save. (Cloudflare's rate limiter, the LIMITER binding, counts the reports of
// one address for a minute to slow floods; it stores nothing here.)
//   POST /api/report  { "player": "<32 hex digits>", "game": "2.0.1", "earned": ["dex_5", ...] }  -> the counts
//   GET  /api/stats                                                                            -> { "players": n, "earned": { id: n } }

// the achievements of the mod's table (src/mod.c); anything else in a report is left out
export const IDS = new Set([
  'fresh_start', 'first_habitat', 'willows_trust', 'wasteland_restored', 'beach_reclaimed', 'ridges_conquered', 'sky_touched',
  'identity_revealed', 'world_restored', 'the_choice', 'true_ending', 'new_beginning', 'the_last_shimmer', 'first_steps',
  'wanderer', 'cartographer', 'world_walker', 'peak_climber', 'night_owl', 'storm_chaser', 'hidden_path', 'secret_keeper',
  'glowing_collector', 'lore_hunter', 'bridge_builder', 'shortcut_finder', 'cave_explorer', 'deep_diver', 'first_friend',
  'growing_community', 'bustling_island', 'full_house', 'dex_complete', 'recipe_collector', 'master_crafter', 'fossil_hunter',
  'fashion_forward', 'transformation_master', 'life_coin_hoarder', 'home_sweet_home', 'habitat_creator', 'master_builder',
  'architect', 'island_rating_3', 'island_rating_5', 'path_network', 'first_wall', 'block_placer', 'mega_builder', 'block_artist',
  'furniture_fanatic', 'interior_designer', 'room_designer', 'outdoor_artisan', 'cloud_pioneer', 'first_visitor', 'world_traveler',
  'party_host', 'coop_builder', 'trader', 'market_maven', 'gift_giver', 'first_harvest', 'crop_diversity', 'seed_saver',
  'fertilizer_master', 'midnight_harvest', 'perfect_farm', 'farmers_dozen', 'agricultural_expert', 'master_chef',
  'dittos_memory', 'full_transform', 'speed_runner', 'peaceful_day', 'fashion_show', 'generous_spirit',
]);
const MIN_GAP = 20;        // seconds between two reports of one player
const BODY_MAX = 8192;

const json = (o, status = 200) => new Response(JSON.stringify(o), { status, headers: { 'content-type': 'application/json', 'cache-control': 'no-store' } });
const STATS_TTL = 60;   // seconds the public counts are kept at Cloudflare's edge: the website asks on every page view

// GET /api/stats for anyone, the website included (the counts hold nothing personal): readable from any origin, and served from the edge's
// cache for STATS_TTL seconds where the Cache API is there, so page views don't each read the database
async function publicStats(req, env, ctx) {
  const cache = typeof caches !== 'undefined' ? caches.default : null, key = new Request(new URL('/api/stats', req.url).toString());
  if (cache) { const hit = await cache.match(key); if (hit) return hit; }
  const res = new Response(JSON.stringify(await stats(env)), { headers: { 'content-type': 'application/json', 'cache-control': `public, max-age=${STATS_TTL}`,
                                                                         'access-control-allow-origin': '*' } });
  if (cache && ctx) ctx.waitUntil(cache.put(key, res.clone()));
  return res;
}

async function stats(env) {
  const r = await env.DB.prepare('SELECT id, n FROM totals').all();
  const out = { players: 0, earned: {} };
  for (const row of r.results) { if (row.id === '_players') out.players = row.n; else out.earned[row.id] = row.n; }
  return out;
}

async function report(req, env) {
  if (env.LIMITER) {   // a few reports a minute from one address
    const { success } = await env.LIMITER.limit({ key: req.headers.get('cf-connecting-ip') || 'unknown' });
    if (!success) return json({ error: 'too many', ...(await stats(env)) }, 429);
  }
  const text = await req.text();
  if (text.length > BODY_MAX) return json({ error: 'too long' }, 413);
  let b;
  try { b = JSON.parse(text); } catch { return json({ error: 'not JSON' }, 400); }
  if (!b || typeof b.player !== 'string' || !/^[0-9a-f]{32}$/.test(b.player) || !Array.isArray(b.earned) || b.earned.length > 200) return json({ error: 'not a report' }, 400);
  const game = typeof b.game === 'string' && /^[0-9.]{1,12}$/.test(b.game) ? b.game : '';
  const ids = [...new Set(b.earned.filter(x => typeof x === 'string' && IDS.has(x)))];
  const now = Math.floor(Date.now() / 1000), day = new Date(now * 1000).toISOString().slice(0, 10);
  const known = await env.DB.prepare('SELECT last FROM players WHERE player = ?').bind(b.player).first();
  if (known && now - known.last < MIN_GAP) return json({ error: 'too soon', ...(await stats(env)) }, 429);
  const res = await env.DB.batch([
    known ? env.DB.prepare('UPDATE players SET last = ?, game = ? WHERE player = ?').bind(now, game, b.player)
          : env.DB.prepare('INSERT OR IGNORE INTO players (player, first_day, last, game) VALUES (?, ?, ?, ?)').bind(b.player, day, now, game),
    ...ids.map(id => env.DB.prepare('INSERT OR IGNORE INTO earned (player, id, day) VALUES (?, ?, ?)').bind(b.player, id, day)),
  ]);
  // the counts go up only for rows that are new
  const up = [];
  if (!known && res[0].meta.changes) up.push('_players');
  ids.forEach((id, i) => { if (res[i + 1].meta.changes) up.push(id); });
  if (up.length) await env.DB.batch(up.map(id => env.DB.prepare('INSERT INTO totals (id, n) VALUES (?, 1) ON CONFLICT(id) DO UPDATE SET n = n + 1').bind(id)));
  return json(await stats(env));
}

export default {
  async fetch(req, env, ctx) {
    const path = new URL(req.url).pathname;
    try {
      if (path === '/api/stats' && req.method === 'GET') return await publicStats(req, env, ctx);
      if (path === '/api/report' && req.method === 'POST') return await report(req, env);
    } catch (e) {
      return json({ error: 'the service failed' }, 500);
    }
    return json({ error: 'not found' }, 404);
  },
};
