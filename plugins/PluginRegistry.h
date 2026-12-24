// SPDX-License-Identifier: AGPL-3.0-only
// Compile-time registry of the trusted built-in network providers. Plugins
// are installed only from an external catalog source; Omni360 ships no
// bundled plugin packages or bundled catalog.
#ifndef OMNI_PLUGIN_REGISTRY_H
#define OMNI_PLUGIN_REGISTRY_H
#include "sdk/PluginHost.h"
#include "netiso/NetIsoLaunchProvider.h"
#include "connectx/ConnectXLaunchProvider.h"

namespace OmniPlugins
{
enum BuiltinPlugin { PluginNetIso, PluginConnectX, BuiltinPluginCount };

inline const PluginDescriptor *BuiltInPlugins()
{
    static const PluginDescriptor descriptors[BuiltinPluginCount] = {
        { PluginSdkVersion, sizeof(PluginDescriptor), "netiso", "Network games (NetISO)",
          "Launch existing network tiles. Requires a working NetISO driver and PC server.",
          "plugin-netiso: ", false, ClaimsNetIso, NetIsoProvider, 0, NetworkNetIso, "NetISO" },
        { PluginSdkVersion, sizeof(PluginDescriptor), "connectx", "Network games (ConnectX)",
          "Read and launch extracted games on an existing ConX: SMB mount. Requires compatible ConnectX.",
          "plugin-connectx: ", false, ClaimsConnectX, ConnectXProvider, 0, NetworkConnectX, "ConnectX" }
    };
    return descriptors;
}

// Stable ID and built-in version metadata for the compiled providers. This
// is not an installable catalog: offers come only from user-added sources.
struct PluginPackage
{
    const char *id;
    const char *version;
    unsigned sdkVersion;
};

inline const PluginPackage *CompiledPluginVersions()
{
    static const PluginPackage packages[BuiltinPluginCount] = {
        { "netiso", "1.0.0", PluginSdkVersion },
        { "connectx", "1.0.0", PluginSdkVersion }
    };
    return packages;
}

// Lifecycle actions. There is no bundled install action; InstallPlugin is
// kept only so old callers are rejected cleanly.
enum PluginAction { InstallPlugin, EnablePlugin, DisablePlugin, UninstallPlugin, InstallCommunityPlugin, UpdatePlugin };
enum { PluginVersionCapacity = 24 };

struct PluginState
{
    bool installed[BuiltinPluginCount];
    bool enabled[BuiltinPluginCount];
    bool community[BuiltinPluginCount];
    char version[BuiltinPluginCount][PluginVersionCapacity];
    PluginState()
    {
        for (int i = 0; i < BuiltinPluginCount; ++i)
        {
            installed[i] = enabled[i] = community[i] = false;
            version[i][0] = '\0';
        }
    }
};

inline bool ValidPluginIndex(int index)
{
    if (index < 0 || index >= BuiltinPluginCount) return false;
    const PluginDescriptor &d = BuiltInPlugins()[index];
    const PluginPackage &p = CompiledPluginVersions()[index];
    return ValidDescriptor(d) && p.id && p.version && *p.version &&
        p.sdkVersion == PluginSdkVersion && strcmp(p.id, d.id) == 0;
}

inline bool ValidPluginVersion(const char *s)
{
    if (!s || !*s) return false;
    const size_t n = strlen(s);
    if (n < 5 || n >= PluginVersionCapacity || n > 15) return false;
    int parts = 1, digits = 0;
    for (size_t i = 0; i < n; ++i)
    {
        const char c = s[i];
        if (c >= '0' && c <= '9')
        {
            if (++digits > 3) return false;
        }
        else if (c == '.')
        {
            if (digits == 0 || ++parts > 3) return false;
            digits = 0;
        }
        else
            return false;
    }
    return digits > 0 && parts == 3;
}

// "plugin-netiso: " -> "plugin-netiso-version: "
inline void PluginVersionKey(const char *settingKey, char *out, size_t capacity)
{
    out[0] = '\0';
    if (!settingKey || !capacity) return;
    const size_t keyLen = strlen(settingKey);
    if (keyLen < 2 || settingKey[keyLen - 2] != ':' || settingKey[keyLen - 1] != ' ')
        return;
    const size_t baseLen = keyLen - 2;
    if (baseLen + strlen("-version: ") + 1 > capacity) return;
    memcpy(out, settingKey, baseLen);
    strcpy(out + baseLen, "-version: ");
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
    if (!state.installed[index])
        strcpy(state.version[index], CompiledPluginVersions()[index].version);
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
        strcpy(state.version[i], CompiledPluginVersions()[i].version);
        char value[32];
        value[0] = '\0';
        if (read && read(BuiltInPlugins()[i].settingKey, value, sizeof(value)))
        {
            value[sizeof(value) - 1] = '\0';
            SetEnabled(state, i, value);
        }
        char key[64], version[PluginVersionCapacity];
        PluginVersionKey(BuiltInPlugins()[i].settingKey, key, sizeof(key));
        version[0] = '\0';
        if (state.installed[i] && key[0] &&
            read && read(key, version, sizeof(version)))
        {
            version[sizeof(version) - 1] = '\0';
            if (ValidPluginVersion(version))
                strcpy(state.version[i], version);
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

inline bool SavePluginVersion(int index, const char *version, WritePluginSetting write)
{
    if (!ValidPluginIndex(index) || !write || !ValidPluginVersion(version)) return false;
    char key[64];
    PluginVersionKey(BuiltInPlugins()[index].settingKey, key, sizeof(key));
    return key[0] && write(key, version);
}

// version is used by InstallCommunityPlugin and UpdatePlugin; when omitted,
// the compiled built-in version is recorded.
inline bool ApplyPluginAction(PluginState &state, int index, PluginAction action, WritePluginSetting write,
                              bool allowCommunity = false, const char *version = 0)
{
    if (!ValidPluginIndex(index) || !write) return false;
    // No bundled plugins are offered, so a local install is always refused.
    if (action == InstallPlugin) return false;
    if (!allowCommunity && (action == InstallCommunityPlugin || action == UpdatePlugin ||
        (action == EnablePlugin && state.community[index])))
        return false;
    PluginState next = state;
    char nextVersion[PluginVersionCapacity];
    strcpy(nextVersion, version && ValidPluginVersion(version) ?
        version : CompiledPluginVersions()[index].version);
    switch (action)
    {
    case InstallCommunityPlugin:
        if (next.installed[index]) return false;
        next.installed[index] = true;
        next.enabled[index] = false;
        next.community[index] = true;
        strcpy(next.version[index], nextVersion);
        break;
    case UpdatePlugin:
        if (!next.installed[index] || strcmp(next.version[index], nextVersion) == 0) return false;
        strcpy(next.version[index], nextVersion);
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
        strcpy(next.version[index], CompiledPluginVersions()[index].version);
        break;
    default: return false;
    }
    if (action == InstallCommunityPlugin || action == UpdatePlugin)
    {
        if (!SavePluginVersion(index, next.version[index], write)) return false;
    }
    if (action != UpdatePlugin)
    {
        const char *value = !next.installed[index] ? "not-installed" : next.community[index] ?
            (next.enabled[index] ? "community-on" : "community-off") : (next.enabled[index] ? "yes" : "off");
        if (!write(BuiltInPlugins()[index].settingKey, value)) return false;
    }
    state = next;
    return true;
}

inline void MaskCommunityPlugins(PluginState &state, bool allowed)
{
    if (!allowed)
        for (int i=0;i<BuiltinPluginCount; ++i)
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
