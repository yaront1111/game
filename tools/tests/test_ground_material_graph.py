import sys
import unittest
from pathlib import Path
from unittest import mock


TOOLS_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS_DIR))

import ground_material_graph as graph  # noqa: E402
import build_ground as builder  # noqa: E402


class GroundMaterialGraphTest(unittest.TestCase):
    def test_parent_uses_procedural_noise_without_third_party_textures(self):
        added = []
        wires = []

        def add(kind, _x, _y, properties=None):
            added.append((kind, properties or {}))
            return f"node-{len(added)}"

        def wire(source, output, target, input_name):
            wires.append((source, output, target, input_name))

        _world, tinted = graph.build_parent(add, wire)

        kinds = [kind for kind, _properties in added]
        self.assertIn("Noise", kinds)
        self.assertNotIn("TextureSampleParameter2D", kinds)
        noise = next(properties for kind, properties in added if kind == "Noise")
        self.assertEqual(0.72, noise["OutputMin"])
        self.assertEqual(1.18, noise["OutputMax"])
        self.assertTrue(any(input_name == "World Position" for *_, input_name in wires))
        self.assertTrue(tinted.startswith("node-"))

    def test_builder_rebuilds_parent_in_place_without_asset_deletion(self):
        expressions = [{"refPath": "/Game/Test.Material:Expression0"}]
        with mock.patch.object(builder.snt, "call") as call, mock.patch.object(
            builder.snt, "rv", side_effect=[True, expressions]
        ):
            builder.ensure_empty_parent()

        operations = [item.args[1] for item in call.call_args_list]
        self.assertEqual(["exists", "get_expressions", "delete_expression"], operations)
        self.assertNotIn("delete", operations)
        self.assertNotIn("create_material", operations)

    def test_builder_never_references_frozen_modular_building_pack(self):
        source = (TOOLS_DIR / "build_ground.py").read_text(encoding="utf-8")
        self.assertNotIn("/Game/ModularBuildingSet", source)


if __name__ == "__main__":
    unittest.main()
