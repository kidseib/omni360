# Omni360 plugin catalog v1

Omni360 no longer ships bundled plugins or a bundled plugin catalog. The
normal distribution contains only the built-in network launch providers
(NetISO and ConnectX) as compiled host code. Plugin offers come from the
separate public repository
[kidseib/omni360-community-plugins](https://github.com/kidseib/omni360-community-plugins),
added by the user under Settings > Plugins > Community sources.

## Catalog URL and format

The expected URL is the raw file on the repository's default branch:

`https://raw.githubusercontent.com/kidseib/omni360-community-plugins/main/catalog.json`

Accepted input in Settings > Plugins:

- **kidseib/o360p** or **kidseib/omni360-community-plugins** (short alias).
- `owner/repository` - the app appends `/main/catalog.json`.
- `owner/repository/branch/catalog.json`.
- `https://github.com/owner/repository` (adds `main/catalog.json`) or
  `https://github.com/owner/repository/blob/branch/catalog.json`.
- `https://raw.githubusercontent.com/owner/repository/branch/catalog.json`.

Backslashes typed on the console keyboard are treated as `/`. HTTP, other
hosts, query strings, fragments, percent encoding, userinfo, path traversal
and non-`.json` links are rejected with a plain reason. A path such as
`maid/catalog.json` is not a repository link: it names a user and a file, and
the URL it would form (`raw.githubusercontent.com/maid/catalog.json`) does
not exist.

Catalog format (schemaVersion 1, pluginSdkVersion 2):

```json
{
  "schemaVersion": 1,
  "pluginSdkVersion": 2,
  "delivery": "bundled",
  "plugins": [
    { "id": "netiso", "version": "1.0.0", "name": "Network games (NetISO)" },
    { "id": "connectx", "version": "1.0.0", "name": "Network games (ConnectX)" }
  ]
}
```

- `schemaVersion` must be 1, `pluginSdkVersion` must match the compiled SDK
  (2), and `delivery` must be `bundled`.
- The JSON must be plain ASCII, at most 16 KiB, nesting at most 8, with no
  backslash escapes. Duplicate top-level fields, duplicate plugin IDs, and
  `url`, `download`, `xex` or `path` fields are rejected.
- Entries whose `id` is not a compiled provider are skipped. Versions must be
  `digits.digits.digits` (at most 15 characters).
- The response must be HTTP 200 with no redirect. Every failure stores and
  shows the reason (HTTP status, size, invalid JSON, wrong schema, and so on).

## Xbox workflow

Settings > Plugins is empty on fresh settings until a community source is
enabled and fetched. Enable **Allow community sources**, add a source (up to
three), and wait for **Ready**. Select **Install from source**, then **Enable**
when ready. Installation registers the matching compiled provider locally and
leaves it off. Disable stops its dashboard integration. Remove appears while
disabled. Refresh fetches again; opening Settings also fetches an unfetched or
failed source again. Discovery needs internet. No manual file copy, native
module load, driver installation or restart is needed to register an offer.

Installation state is in `settings.txt`:

- missing/`not-installed` = not installed
- `off` = installed and disabled (local)
- `yes` = installed and enabled (local)
- `community-off` / `community-on` = installed from a community source

Legacy `on`/`1`/`yes` and `off` keep their explicit state. New or reinstalled
packages are off. Unknown values fail closed. A separate
`plugin-<id>-version: ` key records the registered catalog version; when a
source offers a newer version, the installed row shows **Update**. The update
only re-registers the matching compiled provider at the offered version; it
does not download code.

Turning off community sources hides offers, rejects new requests/activation,
disables community-origin plugins and preserves receipts. Re-enabling never
turns those plugins on automatically. Existing local registrations are
unaffected. The plugin configuration and console files are not deleted by
Remove.

NetISO and ConnectX have independent catalog IDs and settings. Both require
their own separately configured compatible driver. The installer cannot set
up either driver or mount a share. See ../netiso/pc/README.md and
../../docs/dev/CONNECTX-NETISO.md.

## Limits

Provider code is compiled in, not downloaded. Remote executable XEX code
would need a separately reviewed native ABI, permissions and isolation design.
Do not alter launch.ini, DashLaunch, NAND, softmod files or install an
unverified proprietary driver. The ConnectX settings in Omni prepare the
configuration; the native mount itself stays disabled until the verified XDK
interface is answered in `docs/dev/XDK-QUESTIONS.md`.
