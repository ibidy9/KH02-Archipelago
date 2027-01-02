"""Run with Archipelago 0.6.8 and this APWorld on the test path."""
import unittest

from test.general import setup_multiworld
from worlds.kh02 import KH02World
from worlds.kh02.world import FILLER_WEIGHTS
from Fill import distribute_items_restrictive


class LocalPlacement(unittest.TestCase):
    def test_percentages(self):
        for seed in range(60):
            options = {"goal_requirement": seed % 3, "goal": seed % 2}
            if seed >= 3:
                options.update(local_consumables_percentage=(0, 100, 100)[seed % 3],
                               local_wardrobe_percentage=(100, 0, 100)[seed % 3],
                               trap_percentage=10, start_cartwheel=1)
            m = setup_multiworld([KH02World] * 2, seed=seed, options=options)
            for player, world in m.worlds.items():
                # The AP test helper skips Main.py's starting inventory step.
                for name, count in world.options.start_inventory.value.items():
                    for _ in range(count):
                        m.push_precollected(m.create_item(name, player))
                foreign = next(loc for loc in m.get_unfilled_locations(3 - player)
                               if loc.name.endswith("Chest 1"))
                items = [i for i in m.itempool if i.player == player]
                pieces = [i for i in items if i.name in world.wardrobe.all_names]
                progression = [i for i in pieces if i.advancement]
                self.assertEqual(len(progression), 12 if seed % 3 == 2 else 4)
                self.assertTrue(all(foreign.item_rule(i) for i in progression))
                for pool, key in (([i for i in pieces if not i.advancement], "local_wardrobe_percentage"),
                                  ([i for i in items if i.name in FILLER_WEIGHTS], "local_consumables_percentage")):
                    self.assertEqual(sum(not foreign.item_rule(i) for i in pool),
                                     len(pool) * options.get(key, 50) // 100)
            distribute_items_restrictive(m)
            self.assertTrue(m.can_beat_game(), seed)
            self.assertFalse(m.get_unfilled_locations())
            self.assertTrue(all(loc.item_rule(loc.item) for loc in m.get_filled_locations()))
