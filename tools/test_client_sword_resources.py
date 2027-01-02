"""Exercise the final client sword resource gate with synthetic clips."""
from copy import deepcopy
from io import BytesIO
import json
import unittest
from zipfile import ZipFile

from client_layout import RP, valid_sword_resources


def fixture():
    return {"animations": {
        f"animation.epicfight.sword_{i}": {
            "animation_length": 0.6,
            "bones": {"rightarm": {"rotation": {
                "0.0": [0, 0, 0], "0.3": [20, 30, 0], "0.6": [0, 0, 0]
            }}}
        } for i in (1, 2, 3)
    }}


def check(data):
    with ZipFile(BytesIO(), "w") as z:
        if data is not None:
            z.writestr(RP+"animations/epicfight.animation.json", json.dumps(data))
        return valid_sword_resources(z)


class SwordResources(unittest.TestCase):
    def test_complete_tracks(self):
        self.assertTrue(check(fixture()))
        data = fixture()
        data["animations"]["animation.epicfight.sword_1"]["animation_length"] = .6000004
        self.assertTrue(check(data))

    def test_missing_clip(self):
        self.assertFalse(check(None))
        for i in (1, 2, 3):
            data = fixture()
            del data["animations"][f"animation.epicfight.sword_{i}"]
            self.assertFalse(check(data))

    def test_invalid_track_in_any_strike(self):
        bad = [
            None, [0, 0, 0], {"0": [0, 0, 0]},
            {"0": [0, 0, 0], "0.6": [0, 0, 0]},
            {"0.1": [0, 0, 0], "0.6": [0, 90, 0]},
            {"0": [0, 0, 0], "0.5": [0, 90, 0]},
            {"0": [0, 0, 0], "0.7": [0, 90, 0]},
            {"0": [0, 0, 0], "0.0": [0, 90, 0], "0.6": [0, 90, 0]},
            {"0": [0, 0, 0], "nan": [0, 90, 0], "0.6": [0, 90, 0]},
            {"0": [0, 0, 0], "0.6": [0, float("inf"), 0]},
            {"0": [0, 0, 0], "0.6": [0, True, 0]},
        ]
        for i in (1, 2, 3):
            for curve in bad:
                with self.subTest(strike=i, curve=curve):
                    data = fixture()
                    data["animations"][f"animation.epicfight.sword_{i}"]["bones"]["rightarm"]["rotation"] = deepcopy(curve)
                    self.assertFalse(check(data))


if __name__ == "__main__":
    unittest.main()
