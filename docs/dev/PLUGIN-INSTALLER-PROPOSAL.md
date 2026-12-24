# Upstream proposal: Omni plugin catalog and installer

## Why

Add an in-dashboard catalog for extensions; users should not have to transfer
plugin files by hand. Keep optional features isolated rather than enabling
them for everyone. NetISO and ConnectX are separate network providers, and
diagnostics/example are safe sample packages.

## What this branch implements

- Versioned community catalog (JSON schema v1 and compiled SDK v2 providers); no local install offers in preview.4.
- Settings > Plugins per-package Install, Enable, Disable, Remove.
- Install and reinstall are always disabled; explicit previous choices
  migrate. Single settings record per plugin avoids inconsistent state.
- Package IDs match trusted compiled providers; absent/disabled providers
  reserve managed paths so launches cannot fall back around the guard.
- ConnectX probes the configured ConX: library folder asynchronously;
  stale responses cannot replace new settings. NetISO and ConnectX remain
  separate, both depend on independently configured compatible drivers.
- No third-party native XEX loading, remote download, launch.ini edits,
  driver changes, or boot changes.

## Community source preview (implemented)

The community toggle and three source slots are implemented, using the existing HTTPS client and bounded JSON catalog parsing. The community test repository is `kidseib/omni360-community-plugins`. Catalog offers can register only matching trusted compiled providers; no source-supplied XEX, paths or downloads are used. The official verified URL is intentionally empty. Source-origin registrations are disabled when community sources are off; stale fetch results are discarded. See `plugins/catalog/README.md`.

## Requested upstream direction (future verified repository and native/runtime functionality)

Ask upstream whether they would host a dedicated verified catalog repository
(e.g. Omni360-Plugins) under the official project account. Maintain one signed
catalog index and a versioned manifest per package; each release identifies
the publisher, SDK constraints, prerequisites, version, permissions,
downloadable data artifact size/hash and signature if applicable. Use a pinned
official public signing key and a revocation/rollback policy; do not trust a
manifest-provided signing key just because its URL says GitHub.

- Verified official catalog is on by default; catalog visibility does not
  install or enable anything automatically.
- Settings > Plugins > Sources: **Allow community sources (experimental)**
  checkbox, off by default. When enabled, permit adding user-specified HTTPS
  manifest/catalog URLs after explaining that they are not reviewed by Omni.
  Label verified and unverified packages clearly; pin approved source identity
  and never allow an untrusted entry to overwrite a verified package ID.
- Turning the checkbox off stops requests to community sources and hides their
  available packages; stop activation of any community packages already
  installed, but preserve files/configuration so users can inspect/remove them.
- Untrusted sources are for discovery and supported data-only self-tests.
  They do not bypass bounds, path restrictions, compatibility checks, code
  signature checks, or native code restrictions. No arbitrary executable
  loading or unknown driver installs. A real native plugin runtime needs its
  own reviewed ABI, security model and explicit user consent.
- Future downloader: bounded manifest/decompression, allowlisted file types,
  safe relative paths, transactional staging, artifact verification before
  registration, clear failure/rollback, and independent enable choice.

## Acceptance

Fresh dashboard has no installed packages or local install offers; community discovery requires internet, old explicit settings survive, all four package IDs independent,
install/disable/remove never modify boot files or drivers. Hardware tests in
TEST-ON-XBOX.md. The community checkbox and GitHub-source discovery are implemented for bundled registrations; a verified publisher URL/signing key and external payload runtime remain future work.
