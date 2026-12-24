// SPDX-License-Identifier: AGPL-3.0-only
// Compile-time registry. Adding a trusted source plugin means registering
// one descriptor here; the Settings UI iterates this metadata automatically.
#ifndef OMNI_PLUGIN_REGISTRY_H
#define OMNI_PLUGIN_REGISTRY_H
#include "sdk/PluginHost.h"
#include "netiso/NetIsoLaunchProvider.h"
#include "connectx/ConnectXLaunchProvider.h"
#include "diagnostics/DiagnosticsPlugin.h"
#include "example/ExamplePlugin.h"

namespace OmniPlugins
{
enum BuiltinPlugin { PluginNetIso, PluginDiagnostics, PluginExample, PluginConnectX, BuiltinPluginCount };

inline const PluginDescriptor *BuiltInPlugins()
{
    static const PluginDescriptor descriptors[BuiltinPluginCount] = {
        { PluginSdkVersion, sizeof(PluginDescriptor), "netiso", "Network games (NetISO)",
          "Launch existing network tiles. Requires a working NetISO driver and PC server.",
          "plugin-netiso: ", false, ClaimsNetIso, NetIsoProvider, 0, NetworkNetIso, "NetISO" },
        { PluginSdkVersion, sizeof(PluginDescriptor), "diagnostics", "SDK diagnostics",
          "Run a safe SDK check. Does not write files or load kernel modules.",
          "plugin-diagnostics: ", false, 0, 0, CheckSdk, NetworkNone, 0 },
        { PluginSdkVersion, sizeof(PluginDescriptor), "example", "Example plugin (SDK sample)",
          "Claims one sample folder and launches nothing. Safe to leave enabled.",
          "plugin-example: ", false, ClaimsExample, ExampleProvider, CheckExample, NetworkNone, 0 },
        { PluginSdkVersion, sizeof(PluginDescriptor), "connectx", "Network games (ConnectX)",
          "Read and launch extracted games on an existing ConX: SMB mount. Requires compatible ConnectX.",
          "plugin-connectx: ", false, ClaimsConnectX, ConnectXProvider, 0, NetworkConnectX, "ConnectX" }
    };
    return descriptors;
}

// Portable catalog metadata. The id is stable across versions and is
// matched against the in-process descriptor; no URL, path, or executable
// supplied by a catalog has authority to add code.
struct PluginPackage
{
    const char *id;
    const char *version;
    unsigned sdkVersion;
};

inline const PluginPackage *BundledPluginCatalog()
{
    static const PluginPackage packages[BuiltinPluginCount] = {
        { "netiso", "1.0.0", PluginSdkVersion },
        { "diagnostics", "1.0.0", PluginSdkVersion },
        { "example", "1.0.0", PluginSdkVersion },
        { "connectx", "1.0.0", PluginSdkVersion }
    };
    return packages;
}

// The compatible provider table is not an offline catalog. A future release
// can explicitly allow selected local offers; this preview offers none.
inline bool LocalPluginOffer(int index)
{
    (void)index;
    return false;
}

// Installation registers a compiled provider locally.
// No network fetch, external executable, or system driver is involved.
// A single setting per plugin stores the entire lifecycle so installing or
// removing cannot leave independent enabled/installed flags on disk.
enum PluginAction { InstallPlugin, EnablePlugin, DisablePlugin, UninstallPlugin, InstallCommunityPlugin };

struct PluginState
{
    bool installed[BuiltinPluginCount];
    bool enabled[BuiltinPluginCount];
    bool community[BuiltinPluginCount];
    PluginState()
    {
        for (int i = 0; i < BuiltinPluginCount; ++i)
            installed[i] = enabled[i] = community[i] = false;
    }
};

inline bool ValidPluginIndex(int index)
{
    if (index < 0 || index >= BuiltinPluginCount) return false;
    const PluginDescriptor &d = BuiltInPlugins()[index];
    const PluginPackage &p = BundledPluginCatalog()[index];
    return ValidDescriptor(d) && p.id && p.version && *p.version &&
        p.sdkVersion == PluginSdkVersion && strcmp(p.id, d.id) == 0;
}

// Read legacy yes/on/1 as an explicitly enabled installation, and off as
// an existing disabled installation. Missing, uninstalled, malformed or
// unknown values are fail-closed. Fresh installations always start off.
inline bool SetEnabled(PluginState &state, int index, const char *value)
{
    if (!ValidPluginIndex(index)) return false;
    const bool on = value && (strcmp(value, "yes") == 0 ||
        strcmp(value, "on") == 0 || strcmp(value, "1") == 0 || strcmp(value, "community-on") == 0);
    const bool off = value && (strcmp(value, "off") == 0 || strcmp(value, "community-off") == 0);
    state.community[index] = value && (strcmp(value, "community-on") == 0 || strcmp(value, "community-off") == 0);
    state.installed[index] = on || off;
    state.enabled[index] = on;
    return true;
}

typedef bool (*ReadPluginSetting)(const char *key, char *out, size_t outSize);
typedef bool (*WritePluginSetting)(const char *key, const char *value);

inline void LoadPluginSettings(PluginState &state, ReadPluginSetting read)
{
    state = PluginState();
    for (int i = 0; i < BuiltinPluginCount; ++i)
    {
        if (!ValidPluginIndex(i)) continue;
        char value[32];
        value[0] = '\0';
        if (read && read(BuiltInPlugins()[i].settingKey, value, sizeof(value)))
        {
            value[sizeof(value) - 1] = '\0';
            SetEnabled(state, i, value);
        }
    }
}

// Keep the legacy yes/off values for rollback to earlier previews. An
// uninstalled provider writes "not-installed", which older previews also
// interpret as disabled. Write just one key and commit in-memory only on
// success.
inline bool SavePluginEnabled(int index, const PluginState &state, WritePluginSetting write)
{
    if (!ValidPluginIndex(index) || !state.installed[index] || !write) return false;
    return write(BuiltInPlugins()[index].settingKey, state.community[index] ?
        (state.enabled[index] ? "community-on" : "community-off") : (state.enabled[index] ? "yes" : "off"));
}

inline bool ApplyPluginAction(PluginState &state, int index, PluginAction action, WritePluginSetting write,
                              bool allowCommunity = false)
{
    if (!ValidPluginIndex(index) || !write) return false;
    if (action == InstallPlugin && !LocalPluginOffer(index)) return false;
    if (!allowCommunity && (action == InstallCommunityPlugin ||
        (action == EnablePlugin && state.community[index]))) return false;
    PluginState next = state;
    switch (action)
    {
    case InstallPlugin:
    case InstallCommunityPlugin:
        if (next.installed[index]) return false;
        next.installed[index] = true;
        next.enabled[index] = false;
        next.community[index] = action == InstallCommunityPlugin;
        break;
    case EnablePlugin:
        if (!next.installed[index] || next.enabled[index]) return false;
        next.enabled[index] = true;
        break;
    case DisablePlugin:
        if (!next.installed[index] || !next.enabled[index]) return false;
        next.enabled[index] = false;
        break;
    case UninstallPlugin:
        if (!next.installed[index] || next.enabled[index]) return false;
        next.installed[index] = false;
        next.enabled[index] = false;
        next.community[index] = false;
        break;
    default: return false;
    }
    const char *value = !next.installed[index] ? "not-installed" : next.community[index] ?
        (next.enabled[index] ? "community-on" : "community-off") : (next.enabled[index] ? "yes" : "off");
    if (!write(BuiltInPlugins()[index].settingKey, value)) return false;
    state = next;
    return true;
}

inline void MaskCommunityPlugins(PluginState &state, bool allowed)
{
    if (!allowed)
        for (int i=0; i<BuiltinPluginCount; ++i)
            if (state.community[i]) state.enabled[i] = false;
}

inline LaunchPlan ResolveBuiltInLaunch(const Request &request, const Services &services,
                                     const PluginState &state)
{
    bool active[BuiltinPluginCount];
    for (int i = 0; i < BuiltinPluginCount; ++i)
        active[i] = state.installed[i] && state.enabled[i];
    return ResolveManagedLaunch(request, services, BuiltInPlugins(), active, BuiltinPluginCount);
}
}
#endif
