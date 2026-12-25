"""Verify the source-only catalog contract stays aligned with the compiled SDK.

f1850d8 removed the bundled catalog and its old contract test. This test pins
the new contract: no bundled catalog or plugin packages, schema v1 / SDK v2,
the same delivery rule, and the compiled provider metadata the README shows.
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPO = ROOT.parent


class CatalogContract(unittest.TestCase):
    def test_no_bundled_catalog_or_plugins(self):
        self.assertFalse((ROOT / "catalog/catalog.json").exists(),
                         "bundled catalog.json must not return")
        self.assertFalse((ROOT / "example/ExamplePlugin.h").exists(),
                         "bundled example plugin must not return")
        self.assertFalse((ROOT / "diagnostics/DiagnosticsPlugin.h").exists(),
                         "bundled diagnostics plugin must not return")

    def test_catalog_schema_matches_sdk(self):
        catalog = (ROOT / "catalog/CommunityCatalog.h").read_text(encoding="utf-8")
        sdk = (ROOT / "sdk/LaunchProvider.h").read_text(encoding="utf-8")
        self.assertIn('ExactNumber(UniqueField(root, "schemaVersion"), 1)', catalog)
        self.assertIn('ExactNumber(UniqueField(root, "pluginSdkVersion"), PluginSdkVersion)', catalog)
        self.assertIn('ExactString(UniqueField(root, "delivery"), "bundled")', catalog)
        self.assertRegex(catalog, r"CommunityCatalogMax\s*=\s*16384")
        sdk_version = re.search(r"LaunchProviderVersion\s*=\s*(\d+)", sdk)
        self.assertIsNotNone(sdk_version)
        self.assertEqual(sdk_version.group(1), "2")

    def test_compiled_providers_match_readme(self):
        registry = (ROOT / "PluginRegistry.h").read_text(encoding="utf-8")
        block = re.search(r"packages\[BuiltinPluginCount\]\s*=\s*\{(.*?)\};", registry, re.S)
        self.assertIsNotNone(block)
        entries = re.findall(r'\{\s*"([a-z]+)"\s*,\s*"([\d.]+)"\s*,\s*PluginSdkVersion\s*\}',
                             block.group(1))
        self.assertEqual(entries, [("netiso", "1.0.0"), ("connectx", "1.0.0")])
        self.assertEqual(len({p[0] for p in entries}), len(entries))
        readme = (ROOT / "catalog/README.md").read_text(encoding="utf-8")
        self.assertIn('"schemaVersion": 1', readme)
        self.assertIn('"pluginSdkVersion": 2', readme)
        for plugin_id, version in entries:
            self.assertIn('"id": "%s", "version": "%s"' % (plugin_id, version), readme)
        self.assertIn("kidseib/omni360-community-plugins", readme)

    def test_no_legacy_credential_file_in_source(self):
        main = (REPO / "src/main.cpp").read_text(encoding="utf-8", errors="ignore")
        self.assertNotIn("connectx.cred", main)
        self.assertNotIn("CONNECTX_CRED_FILE", main)


if __name__ == "__main__":
    unittest.main()
