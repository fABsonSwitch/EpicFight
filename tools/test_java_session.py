"""Log parsing tests use synthetic data only."""
import unittest

from java_session import CLIPS, NEO, PRESETS, switches


class SessionTests(unittest.TestCase):
    event = "[22Dec2026 19:33:24.130] [Server thread/DEBUG] [epicfight/]: Capability Item Preset: "

    def test_presets(self):
        lines = [self.event + "epicfight:dagger\n"] * 2 + [self.event + "null"]
        entries = list(switches(lines, NEO))
        self.assertEqual(entries[0], ("19:33:24.130", "dagger", ("eviscerate", "blade_rush")))
        self.assertEqual(entries[0], entries[1])
        self.assertEqual(entries[2][1:], ("none", ()))

    def test_ignore_chat_and_startup(self):
        lines = [self.event.replace("DEBUG", "INFO") + "epicfight:sword",
                 self.event.replace("epicfight/", "minecraft/") + "epicfight:sword",
                 self.event.replace("Server thread", "Render thread") + "epicfight:sword",
                 self.event + "epicfight:sword extra", self.event + "other:sword"]
        self.assertEqual(list(switches(lines, NEO)), [])

    def test_versions(self):
        for tool in ("pickaxe", "shovel"):
            lines = [self.event + "epicfight:" + tool]
            self.assertEqual(next(switches(lines, NEO))[2], ("the_guillotine",))
            self.assertEqual(next(switches(lines, PRESETS))[2], ())
        self.assertEqual(CLIPS["grasping_spire"][0], "combat/spear_dash")
        self.assertIn("interact/blade_rush_hit", CLIPS["blade_rush"])
        self.assertEqual(len(CLIPS["liechtenauer"]), 6)


if __name__ == "__main__":
    unittest.main()
