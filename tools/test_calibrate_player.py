import unittest
from calibrate_player import MAPPING, STOCK_NAMES, parse, topology, select, profile


class CalibrationTests(unittest.TestCase):
    def fixture(self):
        names = sorted(STOCK_NAMES)
        root = names.index("root")
        lines = ["[fABs Epic Fight] Epic Fight: source joint Root id=0 parent=-1"]
        for i, name in enumerate(sorted(set(MAPPING.values()) - {"Root"}), 1):
            lines.append(f"[fABs Epic Fight] Epic Fight: source joint {name} id={i} parent=0")
        lines.append("[fABs Epic Fight] EPIC_RIG_STATUS type=player hierarchy=9 resolved=true")
        for i, name in enumerate(names):
            p = -1 if i == root else root
            lines.append(f"[fABs Epic Fight] EPIC_RIG_PARENT type=player hierarchy=9 index={i} name={name} parent={p}")
        return lines

    def test_order_and_profile(self):
        key, rows = select(*parse(self.fixture()))
        self.assertEqual(key, "9")
        self.assertEqual(rows[0], ("root", -1, "Root"))
        self.assertEqual(len(rows), 17)
        self.assertEqual(sum(j != "-" for _, _, j in rows), 10)
        self.assertTrue(profile(rows, [1,0,0,0,1,0,0,0,1], 1, "degrees").startswith("EFRP1 1 degrees"))
        with self.assertRaises(ValueError):
            profile(rows, [0]*9, 1, "degrees")
        with self.assertRaises(ValueError):
            profile(rows, [1,0,0,0,1,0,0,0,1], None, "degrees")

    def test_unresolved(self):
        lines = self.fixture()
        lines[-1] = lines[-1].rsplit("=", 1)[0] + "=-2"
        with self.assertRaises(ValueError):
            select(*parse(lines))
        with self.assertRaises(ValueError):
            select(*parse(self.fixture()[:-1]))
        with self.assertRaises(ValueError):
            topology({0: ("a", 1), 1: ("b", 0)})

    def test_duplicates(self):
        lines = self.fixture()
        with self.assertRaises(ValueError):
            parse(lines + [lines[-1]])
        with self.assertRaises(ValueError):
            topology({0: ("a", -1), 1: ("a", 0)})


if __name__ == "__main__":
    unittest.main()
