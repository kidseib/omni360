"""Verify catalog v1 stays aligned with the compiled installer."""
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class CatalogContract(unittest.TestCase):
    def test_catalog_matches_registry(self):
        data = json.loads((ROOT / "catalog/catalog.json").read_text())
        self.assertEqual(data["schemaVersion"], 1)
        self.assertEqual(data["pluginSdkVersion"], 2)
        self.assertEqual(data["delivery"], "bundled")
        registry = (ROOT / "PluginRegistry.h").read_text()
        entries = re.findall(r'\{ "([a-z]+)", "([\d.]+)", PluginSdkVersion \}', registry)
        self.assertEqual(entries, [(p["id"], p["version"]) for p in data["plugins"]])
        self.assertEqual(len({p["id"] for p in data["plugins"]}), len(entries))
        self.assertTrue(all("requires" in p for p in data["plugins"]))


if __name__ == "__main__":
    unittest.main()
