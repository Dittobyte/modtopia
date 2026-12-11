// node test_worker.mjs: worker.js against the in-memory database (memdb.mjs), and its list of ids against the mod's own table.
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import worker, { IDS } from './worker.js';
import { memdb } from './memdb.mjs';

const env = { DB: memdb() };
const call = async (method, path, body) => {
  const r = await worker.fetch(new Request('https://service.test' + path, { method, body: body === undefined ? undefined : typeof body === 'string' ? body : JSON.stringify(body) }), env);
  return { status: r.status, body: await r.json() };
};
const A = 'a'.repeat(32), B = 'b'.repeat(32);
const realNow = Date.now;
let clock = 1800000000000;
Date.now = () => clock;

// the ids are the mod's
const src = readFileSync(new URL('../src/mod.c', import.meta.url), 'utf8');
const list = src.slice(src.indexOf('k_list[] = {'), src.indexOf('#define NLIST'));
const modIds = [...list.matchAll(/^\s*\{"([a-z0-9_]+)",/gm)].map(m => m[1]);
assert.ok(modIds.length >= 20);
assert.deepEqual([...IDS].sort(), [...modIds].sort());

// nothing yet
assert.deepEqual((await call('GET', '/api/stats')).body, { players: 0, earned: {} });
{   // the website reads the counts: any origin, a short public cache
  const r = await worker.fetch(new Request('https://service.test/api/stats'), env);
  assert.equal(r.headers.get('access-control-allow-origin'), '*');
  assert.match(r.headers.get('cache-control'), /^public, max-age=\d+$/);
  const p = await worker.fetch(new Request('https://service.test/api/report', { method: 'POST', body: '{}' }), env);
  assert.equal(p.headers.get('access-control-allow-origin'), null);   // reports stay for the mod alone
}

// a first report: counted; ids the mod does not have are left out, repeats count once
let r = await call('POST', '/api/report', { player: A, game: '2.0.1', earned: ['first_friend', 'island_rating_3', 'island_rating_3', 'made_up', 7] });
assert.equal(r.status, 200);
assert.deepEqual(r.body, { players: 1, earned: { first_friend: 1, island_rating_3: 1 } });

// the same player again at once: too soon, and nothing changes
r = await call('POST', '/api/report', { player: A, game: '2.0.1', earned: ['first_friend', 'growing_community'] });
assert.equal(r.status, 429);
assert.deepEqual(r.body.earned, { first_friend: 1, island_rating_3: 1 });

// later: only what is new is added
clock += 60000;
r = await call('POST', '/api/report', { player: A, game: '2.0.1', earned: ['first_friend', 'growing_community'] });
assert.deepEqual(r.body, { players: 1, earned: { first_friend: 1, island_rating_3: 1, growing_community: 1 } });

// another player
r = await call('POST', '/api/report', { player: B, game: '2.0.1', earned: ['first_friend'] });
assert.deepEqual(r.body, { players: 2, earned: { first_friend: 2, island_rating_3: 1, growing_community: 1 } });
assert.deepEqual((await call('GET', '/api/stats')).body, r.body);

// a player with nothing earned still counts as a player
r = await call('POST', '/api/report', { player: 'c'.repeat(32), game: 'x', earned: [] });
assert.equal(r.body.players, 3);
assert.equal(env.DB.tables.players.get('c'.repeat(32)).game, '');

// what is not a report
for (const bad of ['not json', { player: 'short', earned: [] }, { player: A.toUpperCase(), earned: [] }, { player: A }, { player: A, earned: 'dex_5' }, null])
  assert.equal((await call('POST', '/api/report', bad)).status, 400);
assert.equal((await call('POST', '/api/report', { player: A, earned: [], pad: 'x'.repeat(9000) })).status, 413);
assert.equal((await call('GET', '/api/report')).status, 404);
assert.equal((await call('GET', '/')).status, 404);
assert.equal((await call('GET', '/api/stats')).body.players, 3);

// the rate limiter, when the service has one: the report is refused before anything is read or kept
const seen = [];
const limited = { DB: env.DB, LIMITER: { limit: async ({ key }) => { seen.push(key); return { success: seen.length < 2 }; } } };
const viaLimiter = () => worker.fetch(new Request('https://service.test/api/report', { method: 'POST', headers: { 'cf-connecting-ip': '192.0.2.7' },
  body: JSON.stringify({ player: 'd'.repeat(32), game: '2.0.1', earned: ['first_friend'] }) }), limited);
assert.equal((await viaLimiter()).status, 200);
const refused = await viaLimiter();
assert.equal(refused.status, 429);
assert.equal((await refused.json()).players, 4);
assert.deepEqual(seen, ['192.0.2.7', '192.0.2.7']);
assert.ok(![...env.DB.tables.players.values()].some(p => JSON.stringify(p).includes('192.0.2.7')));

// only what the schema names is kept
assert.deepEqual(Object.keys(env.DB.tables.players.get(A)).sort(), ['first_day', 'game', 'last']);

Date.now = realNow;
console.log('service: ok');
