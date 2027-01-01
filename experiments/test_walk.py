import unittest
from walk import Walk, LIMIT, ROOMS, DEMO


class WalkTests(unittest.TestCase):
    def test_replay(self):
        for mirror in (True, False):
            w = Walk(mirror=mirror)
            for action in DEMO:
                w.step(action)
            s = w.report()
            self.assertEqual((s["locations"], s["revisits"], s["looks"]), (2, 1, 2))
            self.assertEqual((s["questions"], s["shares"], s["end"]), (1, 1, "stop"))

    def test_mirror(self):
        original, mirrored = Walk(), Walk(mirror=True)
        self.assertNotEqual(original.view(), mirrored.view())
        original.step("right")
        mirrored.step("left")
        self.assertEqual(original.view(), mirrored.view())

    def test_budget(self):
        w = Walk()
        for _ in range(LIMIT):
            w.step("look")
        self.assertEqual(w.end, "limit")
        self.assertEqual(w.options(), [])
        self.assertEqual(w.returns, 0)

    def test_stale(self):
        w = Walk()
        w.step("ahead", fresh=False)
        self.assertEqual((w.place, w.end, w.log), ("start", "stale", []))
        with self.assertRaises(RuntimeError):
            w.step("left")

    def test_edges(self):
        for name in ROOMS:
            for lang in ("ru", "en"):
                w = Walk(lang)
                w.place = name
                self.assertTrue(set(w.exits().values()) <= ROOMS.keys())
                first_view = w.view()
                w.step("look")
                self.assertNotEqual(w.view(), first_view)

    def test_closed_door(self):
        w = Walk()
        w.step("ahead")
        with self.assertRaises(ValueError):
            w.step("ahead")
        self.assertEqual(len(w.log), 1)
        self.assertEqual(w.place, "door")

    def test_early_stop(self):
        w = Walk()
        w.step("stop")
        self.assertEqual(w.report()["locations"], 0)
        with self.assertRaises(RuntimeError):
            w.step("right")


if __name__ == "__main__":
    unittest.main()
