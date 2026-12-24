# Omni360 plugin catalog v1

The four supported provider descriptors use the same schema: stable ID, package version,
required SDK, display name, kind and prerequisites. The matching trusted
provider is compiled into Omni360. See [catalog.json](catalog.json) for the
portable catalog and [PluginRegistry.h](../PluginRegistry.h) for the compiled
catalog and installer. A package ID is not a file path or a command; only
matching built-in IDs are available to this dashboard.

## Xbox workflow

Settings > Plugins is empty on fresh settings until a community source is enabled and fetched. Select Install from source, then Enable when ready. Installation registers matching compiled code locally without enabling it. Disable stops its dashboard integration; Remove
(unregister) appears while disabled. Discovery requires internet; no manual file copy, native module load, driver installation or restart is needed to register an offer. Installation state is a single entry per plugin in settings.txt:
missing/not-installed = not installed, off = installed disabled, yes = installed
enabled. Legacy on/1/yes and off values retain their explicit state on upgrade.
New or reinstalled packages are off. Unknown values fail closed. The plugin
configuration and console files are not deleted by Remove.

NetISO and ConnectX have independent catalog IDs and settings. Both require
their own separately configured compatible driver. The installer cannot set
up either driver or mount a share. See ../netiso/pc/README.md and
../../docs/dev/CONNECTX-NETISO.md.

## Community source test repository (implemented)

The public test repository is [kidseib/omni360-community-plugins](https://github.com/kidseib/omni360-community-plugins). Official verified URL is intentionally unset until upstream supplies its own verified catalog.

- Settings > Plugins > Allow community sources (experimental): off by default.
- Add up to three public GitHub sources by entering owner/repository (main/catalog.json), a GitHub repository URL, or a raw.githubusercontent.com HTTPS JSON URL. Add starts a background fetch; Refresh fetches again, including after restart. Remove forgets the URL and offers, not installed registrations.
- Use **kidseib/o360p** (or **kidseib/omni360-community-plugins**) to test. The short alias is supported from preview.4. Its raw URL is https://raw.githubusercontent.com/kidseib/omni360-community-plugins/main/catalog.json.
- The four per-plugin manifest folders and source headers are reference material. The runtime downloads only the bounded catalog JSON. A compatible catalog offer registers the same trusted code already compiled into Omni, marks the registration as community-origin, and leaves it off. It will not replace an already installed ID. Remove a previous local registration first if you want to test installing that ID from a community source.
- The verified slot is blank; no manifest is called verified. Community manifests cannot select arbitrary code or files. HTTP, other hosts, query strings, path traversal, redirects, unknown IDs and mismatched versions cannot install anything. JSON is ASCII with no escapes, at most 16 KiB and bounded nesting; incompatible entries are skipped, ambiguous duplicate compatible offers fail.
- Turn off community sources: hide offers, reject new requests/activation, disable community-origin plugins and preserve receipts. In-flight HTTPS is allowed to finish but its results are discarded. Re-enabling never automatically turns those plugins on. Existing legacy local installations are unaffected.
- Source installation saves the community origin and lifecycle in settings.txt as community-off/community-on. There is no native payload download.

## Future verified repository and runtime

Provider code is compiled in, not downloaded; no local install catalog is exposed. A future remote catalog may
advertise only supported provider IDs and version compatibility until Omni
has a reviewed package verifier and runtime SDK. For downloadable data-only
packages, pin the publisher, bound file size and extraction, verify integrity
and authenticity with a trusted signing key (not a hash supplied by an
untrusted manifest), reject unsafe paths and unknown IDs, stage and verify
before installing, and keep enable separate. External executable XEX code
would need a separately reviewed native ABI, permissions and isolation
design. Do not silently change launch.ini, DashLaunch, NAND, softmod files
or install an unverified proprietary driver.
