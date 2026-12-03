-- The counting service's tables (D1): npx wrangler d1 execute <database> --remote --file schema.sql
-- A player is a random id made on the player's PC; nothing here says who that is.
CREATE TABLE IF NOT EXISTS players (
  player TEXT PRIMARY KEY,      -- 32 hex digits
  first_day TEXT NOT NULL,      -- the day of its first report (UTC, YYYY-MM-DD)
  last INTEGER NOT NULL,        -- its last report (unix time): two reports must be 20 s apart
  game TEXT NOT NULL            -- the game version it last reported from
);
CREATE TABLE IF NOT EXISTS earned (
  player TEXT NOT NULL,
  id TEXT NOT NULL,             -- an achievement of the mod's table
  day TEXT NOT NULL,            -- the day it was first reported
  PRIMARY KEY (player, id)
);
-- what the answers are made of: one row an achievement, and '_players' for the number of players
CREATE TABLE IF NOT EXISTS totals (
  id TEXT PRIMARY KEY,
  n INTEGER NOT NULL
);
