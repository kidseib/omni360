# Windows pass 4 — review pack, hardening, handoff proof

Branch `windows/plugin-preview`, pass 3 commit `25e65ca`, base
`experimental/plugin-sdk` at `54368d2`. No push was attempted. No XEX was built:
Visual Studio 2010 and the authorized Xbox 360 XDK are not installed here. No
console was contacted or changed. No new features were started.

## 1. Review pack

`docs/dev/REVIEW-PACK.md` is written for a reviewer who has read nothing else:
branch changes area by area with files and reasons, risks to check first exact
test evidence and commands, hardware-only questions, licensing state, and next
actions with the two blockers.

## 2. Defects found and fixed

1. **Offline probe could block the UI and launch path.** `NetworkReachableProbe`
   in `src/Launch.cpp` ran a non-blocking TCP connect with a 250 ms `select` on
   every caller (library naming and launch), so a slow or silent address could
   delay a frame or launch. Fixed: a worker thread (`NetIsoProbeWorker`) probes
   every 3 s and stores the result in an atomic; the callback only reads that
   cached value. A hard cap (`g_netIsoProbeLock`) protects the host string, bad
   addresses read offline, and a missing socket layer returns "not ready" so the
   previous/unknown answer (online) is kept instead of a false offline at
   startup. Configure resets to unknown and wakes the worker. `src/Launch.cpp`,
   `src/Launch.h`.
2. **Same-title local/network collision with missing media/disc IDs.**
   `MergeNewGames` skipped the whole merge loop for a folder game with
   `mediaId == 0` (`noIds`), so a local folder and a NetISO tile with the same
   title ID could both stay listed. `PreferLocalNetworkCopy` also required exact
   media ID and disc equality. Fixed: a zero media ID or disc number is treated
   as unknown in `PreferLocalNetworkCopy`, so the local copy wins; known
   different releases on the same title ID are still kept. `MergeNewGames` now
   lets no-media-ID entries through only for the local-vs-network rule.
   `plugins/sdk/PluginHost.h`, `src/main.cpp`, `plugins/tests/plugin_host_test.cpp`.
3. **Settings rewrites could alter malformed or long lines.** `SetSettingsValue`
   and `WriteSettingsLines` read lines into fixed char buffers (512) and copied
   them with `strlen`, which could split long lines or cut at NUL bytes while
   preserving unknown keys. Fixed with `SettingsGetsWholeLine`, using
   `std::string` line slices, so comments, unknown keys and malformed bytes stay
   byte for byte and only the target key line changes. Missing, truncated or
   malformed plugin values still read as disabled (safe default).
   `LoadPluginSettings` now skips invalid descriptors before calling a read
   callback. `src/main.cpp`, `plugins/PluginRegistry.h`,
   `plugins/tests/plugin_host_test.cpp`.
4. **Network root could be walked by Storage.** `FillStorageRequest` skipped
   network folder games but still added a games folder path to the storage
   roots even if it was `Hdd1:\NetISO`. Fixed: `IsPluginNetworkFolder` filters
   network roots too, so totals and `RemoveTitleContent` never walk/delete under
   a network folder. `src/Launch.cpp`, `src/Launch.h`, `src/main.cpp`,
   `plugins/tests/plugin_host_test.cpp`.
5. **Example plugin safety re-checked.** No harmful defect found: it claims only
   `Hdd1:\ExamplePlugin\Demo`, always blocks and does no I/O. The host test now
   asserts that even when enabled with a file callback that always says "file
   exists" and a probe callback, it calls neither and sets no executable path.

Not compiled here: `src/Launch.cpp`, `src/main.cpp` and the XDK project need
VS2010 + XDK. The SDK/provider logic was compiled and tested on the host.

## 3. Handoff proof

In fresh clones of `experimental/plugin-sdk` at `54368d2`
(`ec626f6fa949ef431257e75d77dc927f701509b4` tree):

- Applying the six pass 1-3 patches in order with `git am` gave tree
  `efcb9cf409cf0afe7f69e1b9cde02deccf01c4e6`, equal to `25e65ca`'s tree
  (`PATCH_TREE_MATCH=YES`; new commit hash differs only by committer/date).
- Restoring from `windows-plugin-preview.bundle` in a second clean clone gave
  commit `25e65ca90aca87be687f693691b040f10ee0063c` and the same tree
  `efcb9cf409cf0afe7f69e1b9cde02deccf01c4e6` (`BUNDLE_TREE_MATCH=YES`,
  `BUNDLE_COMMIT_MATCH=YES`).
- Log: `test-logs/pass4-handoff-verify.log` in the ZIP. The refreshed ZIP carries
  a new bundle and a seven-patch series through the pass 4 commit; its restore
  check is in `test-logs/pass4-handoff-verify-refreshed.log`.

## 4. Test results

| Test | Result |
| --- | --- |
| `g++ -std=c++98 -Wall -Wextra -Werror -pedantic plugins/tests/launch_provider_test.cpp` + run | PASS |
| `g++ -std=c++98 -Wall -Wextra -Werror -pedantic plugins/tests/plugin_host_test.cpp` + run | PASS (new settings/unknown-key/collision/example cases) |
| ASan/UBSan host builds | SKIPPED: MinGW w64devkit has no libasan/libubsan |
| `py_compile OmniNetISO.py test_bridge.py` | PASS |
| `python -m unittest -v test_bridge` (no source) | PASS: 12 passed, 2 integration skipped |
| `TEST-OMNI-NETISO.cmd` with fresh temporary `LOCALAPPDATA` (real pinned download) | PASS: exit 0, `PASS:` line |
| Pass 3 pinned-source integration (14/14) and CLI self-test (Python unchanged in pass 4) | PASS (pass 3 logs) |
| Six patches applied in fresh clone at `54368d2` | PASS: tree equals `25e65ca` tree |
| Bundle restored in fresh clone at `54368d2` | PASS: commit `25e65ca`, same tree |
| `python tools/check_doc_links.py` | PASS |
| Build script real detection on this laptop | PASS: one clear missing-VS2010 error |
| Real VS2010 + XDK build / XEX2 magic / Title ID / SHA256 | SKIPPED/FAIL: no VS2010/XDK, no XEX |
| Hardware run | SKIPPED: no console; no hardware claims |

Logs: `pass4-*.log` in the build logs folder on the build laptop.

## 5. Remaining blockers

1. Authorized Visual Studio 2010 with Visual C++ and the official Xbox 360 XDK
   are not installed on this laptop; `src/Launch.cpp` and `src/main.cpp` changes
   are still uncompiled until Josh builds them.
2. `ErrorSeib` is pull-only on `kidseib/omni360`; commits are local only. The ZIP
   bundle, patches, PR body and commands let a write-enabled account push.
3. No hardware test: offline probe UI behaviour, Storage/deletion accounting,
   local-vs-network library merge, example plugin and the console build all need
   Josh's Xbox and authorized XDK. NetISO on BadAvatar/XeUnshackle is still
   unverified (`BADAVATAR-NETISO.md`).

## 6. Next step for Josh

Fetch the pass 4 bundle (or apply the seven patches), run the two push/PR
commands in `PUSH-COMMANDS.txt` from a write-enabled clone, then build on a PC
with VS2010 C++ and the authorized XDK, run `TEST-OMNI-NETISO.cmd`, and follow
`docs/dev/REVIEW-PACK.md`, `TEST-ON-XBOX.md` and `BADAVATAR-NETISO.md`.
