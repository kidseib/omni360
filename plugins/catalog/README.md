# Omni360 plugin catalog v1

The four bundled packages use the same schema: stable ID, package version,
required SDK, display name, kind and prerequisites. The matching trusted
provider is compiled into Omni360. See [catalog.json](catalog.json) for the
portable catalog and [PluginRegistry.h](../PluginRegistry.h) for the compiled
catalog and installer. A package ID is not a file path or a command; only
matching built-in IDs are available to this dashboard.

## Xbox workflow

Settings > Plugins lists available packages. Select Install, then Enable
when ready. Install registers a bundled provider locally without enabling it
or reading the network. Disable stops its dashboard integration; Remove
(unregister) appears while disabled. No manual file copy, internet access,
native module load, driver installation or restart is needed to install a
bundled entry. Installation state is a single entry per plugin in settings.txt:
missing/not-installed = available, off = installed disabled, yes = installed
enabled. Legacy on/1/yes and off values retain their explicit state on upgrade.
New or reinstalled packages are off. Unknown values fail closed. The plugin
configuration and console files are not deleted by Remove.

NetISO and ConnectX have independent catalog IDs and settings. Both require
their own separately configured compatible driver. The installer cannot set
up either driver or mount a share. See ../netiso/pc/README.md and
../../docs/dev/CONNECTX-NETISO.md.

## Future independent repository

Suggested repository: kidseib/omni360-plugins (not created by this change).
One catalog for all plugins, not one repository per provider:

    catalog.json
    plugins/netiso/manifest.json
    plugins/connectx/manifest.json
    plugins/diagnostics/manifest.json
    plugins/example/manifest.json
    releases/<id>/<version>/...

The first version is bundled, not downloaded. A future remote catalog may
advertise only supported provider IDs and version compatibility until Omni
has a reviewed package verifier and runtime SDK. For downloadable data-only
packages, pin the publisher, bound file size and extraction, verify integrity
and authenticity with a trusted signing key (not a hash supplied by an
untrusted manifest), reject unsafe paths and unknown IDs, stage and verify
before installing, and keep enable separate. External executable XEX code
would need a separately reviewed native ABI, permissions and isolation
design. Do not silently change launch.ini, DashLaunch, NAND, softmod files
or install an unverified proprietary driver.
