"""Verify the source-plugin catalog contract matches the core SDK.

The core dashboard compiles no plugins: plugin source lives in
kidseib/omni360-community-plugins and plugin records are installed from a
catalog source (delivery "source"). No bundled catalog, provider code or
provider tests live in this repository.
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
        for provider in ("connectx", "netiso"):
            self.assertFalse((ROOT / provider).exists(),
                             "plugin provider source must live in the plugin repository")
        self.assertFalse((REPO / "native").exists(),
                         "ConnectX boot host source must live in the plugin repository")

    def test_no_compiled_providers_in_registry(self):
        registry = (ROOT / "PluginRegistry.h").read_text(encoding="utf-8")
        self.assertNotIn('"netiso"', registry)
        self.assertNotIn('"connectx"', registry)
        self.assertNotIn("CompiledPluginVersions", registry)
        self.assertNotIn("netiso/NetIsoLaunchProvider.h", registry)
        self.assertNotIn("connectx/ConnectXLaunchProvider.h", registry)
        self.assertIn("RegisterPluginDescriptor", registry)

    def test_catalog_schema_matches_source_model(self):
        catalog = (ROOT / "catalog/CommunityCatalog.h").read_text(encoding="utf-8")
        sdk = (ROOT / "sdk/LaunchProvider.h").read_text(encoding="utf-8")
        self.assertIn('ExactNumber(UniqueField(root, "schemaVersion"), 1)', catalog)
        self.assertIn('ExactNumber(UniqueField(root, "pluginSdkVersion"), PluginSdkVersion)', catalog)
        self.assertIn('ExactString(UniqueField(root, "delivery"), "source")', catalog)
        self.assertRegex(catalog, r"CommunityCatalogMax\s*=\s*16384")
        sdk_version = re.search(r"LaunchProviderVersion\s*=\s*(\d+)", sdk)
        self.assertIsNotNone(sdk_version)
        self.assertEqual(sdk_version.group(1), "2")

    def test_readme_describes_source_plugins(self):
        readme = (ROOT / "catalog/README.md").read_text(encoding="utf-8")
        self.assertIn('"schemaVersion": 1', readme)
        self.assertIn('"pluginSdkVersion": 2', readme)
        self.assertIn('"delivery": "source"', readme)
        self.assertIn("kidseib/omni360-community-plugins", readme)
        self.assertNotIn('"delivery": "bundled"', readme)

    def test_no_legacy_credential_file_in_source(self):
        main = (REPO / "src/main.cpp").read_text(encoding="utf-8", errors="ignore")
        self.assertNotIn("connectx.cred", main)
        self.assertNotIn("CONNECTX_CRED_FILE", main)


if __name__ == "__main__":
    unittest.main()
