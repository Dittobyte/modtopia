# Recompia Events

This folder holds the live events for the **Recompia Events** mod. The mod reads `index.json` and the listed event files directly from
GitHub (`main`) at run time, so adding or removing an event needs no mod update.

## Writing an event

1. Pick an `id` using only lowercase letters, digits and dashes (`a-z`, `0-9`, `-`, 1 to 47 characters). **Never reuse an id:** each
   player's save remembers claimed events by `id`, so reusing an old id skips anyone who claimed the earlier event.
2. Create `events/<id>.json` matching `schema.json`:

```json
{
  "format": 1,
  "id": "new-year-2027",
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
- `title`: up to 95 UTF-8 bytes, no control characters.
- `text`: up to 255 UTF-8 bytes, shown with the gift, no control characters.
- `starts` and `ends`: real calendar dates (`YYYY-MM-DD`, both days included, in the player's own local date), with `ends >= starts`.
- `gifts`: 1 to 8 entries. Each has `item` (`1` to `5999`), `name` (human-readable label required for review), and `count` (`1` to `99`).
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
  checker). Once an event is gone from `index.json`, the mod drops it on the next refresh. Still never reuse its `id`.

## New kinds of events

Format `1` only supports item gifts. Anything beyond item gifts (quests, challenges, etc.) requires a new mod version and a higher `format`
number. Older versions of the mod ignore higher-format events cleanly and keep working with format `1` events.
