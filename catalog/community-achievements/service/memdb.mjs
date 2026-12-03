// An in-memory stand-in for the D1 database, with just the statements worker.js sends: for the test and for the local server
// (no Cloudflare account needed).
export function memdb() {
  const T = { players: new Map(), earned: new Map(), totals: new Map() };
  const run = (sql, a) => {
    if (sql.startsWith('SELECT id, n FROM totals')) return { results: [...T.totals].map(([id, n]) => ({ id, n })) };
    if (sql.startsWith('SELECT last FROM players')) return { results: T.players.has(a[0]) ? [{ last: T.players.get(a[0]).last }] : [] };
    if (sql.startsWith('UPDATE players')) { const p = T.players.get(a[2]); p.last = a[0]; p.game = a[1]; return { meta: { changes: 1 } }; }
    if (sql.startsWith('INSERT OR IGNORE INTO players')) {
      if (T.players.has(a[0])) return { meta: { changes: 0 } };
      T.players.set(a[0], { first_day: a[1], last: a[2], game: a[3] });
      return { meta: { changes: 1 } };
    }
    if (sql.startsWith('INSERT OR IGNORE INTO earned')) {
      const k = a[0] + '|' + a[1];
      if (T.earned.has(k)) return { meta: { changes: 0 } };
      T.earned.set(k, a[2]);
      return { meta: { changes: 1 } };
    }
    if (sql.startsWith('INSERT INTO totals')) { T.totals.set(a[0], (T.totals.get(a[0]) || 0) + 1); return { meta: { changes: 1 } }; }
    throw new Error('unexpected SQL: ' + sql);
  };
  const stmt = (sql, args = []) => ({
    sql, args,
    bind: (...a) => stmt(sql, a),
    all: async () => run(sql, args),
    first: async () => run(sql, args).results[0] || null,
    run: async () => run(sql, args),
  });
  return { tables: T, prepare: sql => stmt(sql), batch: async list => list.map(s => run(s.sql, s.args)) };
}
