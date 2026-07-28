import ast
import unittest
from pathlib import Path


BUILD_CITY = Path(__file__).resolve().parents[1] / "build_city.py"


class BuildCityGroundContractTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = BUILD_CITY.read_text(encoding="utf-8")
        cls.tree = ast.parse(cls.source)

    def test_regen_uses_ground_detail_materials(self):
        expected = {
            "PARK": "ParkTex",
            "ROAD_V": "RoadTexV",
            "ROAD_H": "RoadTexH",
            "PLAZA": "PlazaTex",
        }
        assignments = {}
        for node in ast.walk(self.tree):
            if not isinstance(node, ast.Assign) or len(node.targets) != 1:
                continue
            target = node.targets[0]
            if not isinstance(target, ast.Name) or target.id not in expected:
                continue
            if isinstance(node.value, ast.Call) and node.value.args:
                assignments[target.id] = ast.literal_eval(node.value.args[0])
        self.assertEqual(expected, assignments)

    def test_regen_ground_helper_disables_nav_and_collision(self):
        function = next(
            node
            for node in self.tree.body
            if isinstance(node, ast.FunctionDef) and node.name == "ground"
        )
        body = ast.unparse(function)
        self.assertIn("'bCanEverAffectNavigation': False", body)
        self.assertIn("remote_component_tools.set_no_collision(component)", body)

    def test_crossing_road_orientations_have_deterministic_draw_order(self):
        self.assertIn("2.0, ROAD_V, \"City/Roads\")", self.source)
        self.assertIn("2.1, ROAD_H, \"City/Roads\")", self.source)

    def test_density_tuning_and_no_pcg_are_mirrored(self):
        function = next(
            node
            for node in self.tree.body
            if isinstance(node, ast.FunctionDef) and node.name == "fill_park"
        )
        pitch_values = [
            node.value
            for node in ast.walk(function)
            if isinstance(node, ast.Constant) and node.value == 880
        ]
        self.assertEqual([880, 880], pitch_values)
        self.assertIn("> 0.55:  # H-1.5", self.source)
        self.assertNotIn("PCG", self.source)


if __name__ == "__main__":
    unittest.main()
