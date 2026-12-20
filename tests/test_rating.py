"""Regression checks for rating retries and manual issue closures."""
import json
from pathlib import Path
import tempfile
import unittest

from scripts import rating


class RatingHistory(unittest.TestCase):
    def test_latest_valid_issue_wins_across_retries(self):
        def issue(number, vote, state="closed"):
            payload = dict(v=1, uuid="00000000-0000-4000-8000-000000000001", mod="example", vote=vote)
            return dict(number=number, title="rating", state=state, body=json.dumps(payload))

        with tempfile.TemporaryDirectory() as hub:
            path = Path(hub, "ratings.json")
            issues = [issue(3, 2, "open"), issue(2, -1), issue(1, 1, "open")]
            results = rating.process(issues, {"example"}, hub)
            self.assertEqual([(r["number"], r["ok"]) for r in results], [(1, True), (3, False)])
            self.assertEqual(json.loads(path.read_text())["mods"], {"example": {"up": 0, "down": 1}})
            before = path.read_bytes()
            rating.process(issues[::-1], {"example"}, hub)
            self.assertEqual(path.read_bytes(), before)
            rating.process([issue(4, 0), *issues], {"example"}, hub)
            self.assertEqual(json.loads(path.read_text())["mods"], {})


if __name__ == "__main__":
    unittest.main()
