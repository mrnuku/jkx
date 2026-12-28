# Copyright (C) 2026 JKX
"""Deterministic planning checks without a compiler or live database."""
from copy import deepcopy
from graphlib import CycleError
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import sourcemap_xl as xl


def row(name, **states):
    variants = {v: dict(status={"rule": states.get(v, "implemented")}) for v in xl.VARIANTS}
    return dict(id="npc." + name, area="npc", outcomes={"rule": "decision"}, variants=variants)


def target(r, folder, users, name="route"):
    path = f"src/game/jkx/{folder}/{name}.cpp"
    desc = dict(file=path, function=name, usr=name, line=4, endLine=8, dependencies=[])
    t = dict(symbol=path + ":" + name, descriptor=desc,
             sharing=dict(variants=users, notes="dispatch", evidence="inventory.md#anchor"))
    if not users:
        t["sharing"]["inactive"] = True
    r.setdefault("blockMap", []).append(dict(id=r["id"] + "." + name, subsystem="npc",
        responsibility=r["id"].split(".")[1], mode="mp" if any(v.endswith("mp") for v in users) else "sp",
        jk2=[{}], jk3=[{}], jkx=[t]))
    return t


def plan(rows, rules):
    return xl.discover(dict(schema=5, responsibilities=rows), rules)


CHAIN = """leaf | Consumer | mid | npc:c
mid | Intermediate | base | npc:b
base | Producer | - | npc:a
free | Independent | - | npc:d"""


class Planner(unittest.TestCase):
    def test_priority_and_transitive_order(self):
        rows = [row(n, jk3sp="partial") for n in "abcd"]
        p = plan(rows, CHAIN)
        self.assertEqual(p, plan(rows[::-1], CHAIN))
        self.assertEqual([g["key"] for g in p["batches"]], ["base", "mid", "free", "leaf"])
        self.assertEqual(p["batches"][0]["downstream"], ["leaf", "mid"])
        rows[0]["variants"]["jk2sp"]["status"]["rule"] = "blocked"
        q = plan(rows, CHAIN)
        self.assertEqual([g["key"] for g in q["batches"]], ["free", "base", "mid", "leaf"])
        self.assertEqual(q["batches"][-1]["exposure"], 1)
        self.assertEqual(q["batches"][1]["held"][0]["variant"], "jk2sp")

    def test_scope_and_unassigned(self):
        rows = [row("a", jk3mp="missing"), row("b", jk2sp="partial"),
                row("c", jk3mp="blocked"), row("d", jk2mp="inactive"), row("e", jk2mp="open")]
        rows[1]["variants"]["jk3mp"] = {"excluded": "No retail path"}
        p = plan(rows, CHAIN)
        self.assertEqual([g["requires"] for g in p["batches"]], [{}, {}])
        self.assertEqual(p["blockedOnly"][0]["key"], "leaf")
        self.assertEqual(p["inactive"][0]["id"], "npc.d")
        self.assertEqual(p["unassigned"][0]["id"], "npc.e")

    def test_policy_rejects_bad_edges_and_duplicate_ids(self):
        rows = [row(n) for n in "abcd"]
        with self.assertRaises(CycleError):
            plan(rows, CHAIN.replace("Producer | -", "Producer | leaf"))
        for rules in (CHAIN.replace("Consumer | mid", "Consumer | typo"), CHAIN + " a", CHAIN + " unknown"):
            with self.assertRaises(ValueError):
                plan(rows, rules)

    def test_mixed_and_ownership_only(self):
        rows = [row(n, jk3sp="partial") for n in "abcd"]
        target(rows[0], "jk2mp", ["jk2mp", "jk3mp"])
        target(rows[1], "jk2mp", ["jk2mp"])
        target(rows[2], "common", ["jk3sp"], "local")
        extra = row("done")
        target(extra, "sp", ["jk3mp"])
        target(extra, "sp", [], "off")
        rows.append(extra)
        original = deepcopy(rows)
        p = plan(rows, CHAIN)
        self.assertEqual(rows, original)
        self.assertEqual(p["counts"], dict(mixed=1, candidate=2, targets=4, conflicts=2))
        self.assertEqual(p["residual"][0]["conflicts"], 1)
        routes = {c["id"]: (c["owner"], c["scope"]) for f in p["files"].values() for c in f["conflicts"]}
        self.assertEqual(routes, {"npc.a": ("npc", "mp"), "npc.done": ("npc", "jk3mp")})
        self.assertEqual(len(p["batches"][0]["files"]), 1)
        self.assertEqual(list(p["batches"][1]["alsoTouches"].values()), ["base"])
        self.assertIn("4 active JKX targets", xl.render(p))

    def test_calls_are_leads_and_pending_fails(self):
        rows = [row(n, jk3sp="partial") for n in "abcd"]
        caller = target(rows[0], "sp", ["jk3sp"])
        target(rows[2], "sp", ["jk3sp"], "consumer")
        caller["descriptor"]["dependencies"] = [dict(usr="consumer")]
        p = plan(rows, CHAIN)
        self.assertIn("leaf", p["batches"][0]["related"])
        self.assertFalse(p["batches"][0]["requires"])
        caller["sharing"] = "pending"
        with self.assertRaisesRegex(ValueError, "pending"):
            plan(rows, CHAIN)

    def test_schedule_detects_same_size_swaps(self):
        rows = [row(n, jk3sp="partial") for n in "abcd"]
        swapped = CHAIN.replace("npc:a", "npc:x").replace("npc:b", "npc:a").replace("npc:x", "npc:b")
        self.assertNotEqual(xl.render(plan(rows, CHAIN)), xl.render(plan(rows, swapped)))

    def test_publication_preserves_history_and_rejects_stale_schedule(self):
        Path(".tmp").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=".tmp") as work:
            path = Path(work)
            policy = path / "rules.txt"
            policy.write_text(CHAIN, encoding="utf8")
            roadmap = path / "roadmap.md"
            roadmap.write_text(f"history\n{xl.START}\n{xl.END}\nkeep\n", encoding="utf8")
            rows = [row(n, jk3sp="partial") for n in "abcd"]
            with (patch.object(xl, "POLICY", policy), patch.object(xl.batches.blocks, "OUT", path),
                  patch.object(xl.store, "workspace", return_value=path),
                  patch.object(xl.store, "load", return_value=dict(schema=5, responsibilities=rows))):
                xl.run("write", path, roadmap)
                published = roadmap.read_bytes()
                self.assertTrue(published.startswith(b"history\n") and published.endswith(b"\nkeep\n"))
                xl.run("check", path, roadmap)
                rows[0]["variants"]["jk3sp"]["status"]["rule"] = "implemented"
                with self.assertRaisesRegex(ValueError, "Stale XL"):
                    xl.run("check", path, roadmap)
                self.assertEqual(published, roadmap.read_bytes())


if __name__ == "__main__":
    unittest.main()
