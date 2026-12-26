# Recompia Events

This folder holds the live events for the **Recompia Events** mod. The mod reads `index.json` and the listed event files directly from
GitHub (`main`) at run time, so adding or removing an event needs no mod update.

Players get an event's gift from the game's own **Mystery Gifts**: at a PC, Get Items > Mystery Gifts > Get via Internet. The event's title is
the gift's name there, and later in the list of past gifts.

## Writing an event

1. Pick an `id` using only lowercase letters, digits and dashes (`a-z`, `0-9`, `-`, 1 to 47 characters). **Never reuse an id.**
   Also take the next free `number`, from 1024 up. **Never reuse a number:** the player's save remembers a received gift by it, so anyone who
   got the earlier gift would be refused the new one.
2. Create `events/<id>.json` matching `schema.json`:

```json
{
  "format": 1,
  "id": "new-year-2027",
  "number": 1024,
  "title": "Happy New Year!",
  "text": "Thanks for playing! Here is a small gift to start the year.",
  "starts": "2026-12-31",
  "ends": "2027-01-14",
  "gifts": [
    { "item": 92, "name": "Star Piece", "count": 3 }
  ]
}
```

Rules:
- `format`: `1` (item gifts only).
- `id`: matches the filename without `.json`.
- `number`: `1024` to `1262`, not used by any event before (the git history of this folder has them all).
- `title`: up to 95 UTF-8 bytes, no control characters, no `<` or `>`. Keep it to about 30 plain letters: the game's font has no emoji.
- `text`: up to 255 UTF-8 bytes, shown when the player is told about the gift, no control characters.
- `starts` and `ends`: real calendar dates (`YYYY-MM-DD`, both days included, in the player's own local date), with `ends >= starts`.
- `gifts`: 1 to 6 entries. Each has `item` (`1` to `5999`), `name` (human-readable label required for review), and `count` (`1` to `99`).
- Each JSON file must be 16,384 bytes or smaller.
3. Add `"<id>.json"` to the `"events"` array in `events/index.json` (at most 32 events, no duplicates).

## Testing an event locally

1. Run the checker:
   ```sh
   python scripts/check_events.py
   ```
2. Try it in the game without touching GitHub or your saved offline cache by setting `RECOMPIA_EVENTS_DIR` to your local `events` folder.
   The mod re-reads that folder every 5 seconds.

## Publishing and withdrawing

- Open a pull request. The Events workflow runs `scripts/check_events.py` automatically.
- **Merging to `main` publishes the event to every player.** Running games check for updates every 30 minutes.
- **Withdrawing an event:** remove its line from `events/index.json` (and delete its `.json` file so the folder stays in sync with the
  checker). Once an event is gone from `index.json`, the mod drops it on the next refresh. Still never reuse its `id` or `number`.

## New kinds of events

Format `1` only supports item gifts. Anything beyond item gifts (quests, challenges, etc.) requires a new mod version and a higher `format`
number. Older versions of the mod ignore higher-format events cleanly and keep working with format `1` events.
