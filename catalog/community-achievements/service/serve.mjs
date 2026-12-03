// node serve.mjs [port] [players]: worker.js on this PC (http://localhost:8791 by default) with the in-memory database, for trying the mod
// without Cloudflare. "players" made-up players are counted first, so there are shares to show; everything is gone when it stops.
import { createServer } from 'node:http';
import worker, { IDS } from './worker.js';
import { memdb } from './memdb.mjs';

const port = +(process.argv[2] || 8791), made = +(process.argv[3] || 0);
const env = { DB: memdb() };
const ids = [...IDS];
for (let i = 0; i < made; i++) {
  const earned = ids.filter((id, k) => (i * 7 + k * 3) % 10 < 10 - (k % 9));   // a spread: some common, some rare
  await worker.fetch(new Request('http://localhost/api/report', { method: 'POST', body: JSON.stringify({ player: i.toString(16).padStart(32, '0'), game: '2.0.1', earned }) }), env);
}
createServer(async (req, res) => {
  const chunks = [];
  for await (const c of req) chunks.push(c);
  const body = Buffer.concat(chunks);
  const r = await worker.fetch(new Request('http://localhost' + req.url, { method: req.method, body: body.length ? body : undefined }), env);
  const text = await r.text();
  console.log(new Date().toISOString().slice(11, 19), req.method, req.url, body.length ? body.toString() : '', '->', r.status, text.slice(0, 200));
  res.writeHead(r.status, { 'content-type': 'application/json' });
  res.end(text);
}).listen(port, '127.0.0.1', () => console.log(`the counting service on http://localhost:${port} (${made} made-up players)`));
