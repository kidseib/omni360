// SPDX-License-Identifier: AGPL-3.0-only
// Compile-time registry. Adding a trusted source plugin means registering
// one descriptor here; the Settings UI iterates this metadata automatically.
#ifndef OMNI_PLUGIN_REGISTRY_H
#define OMNI_PLUGIN_REGISTRY_H
#include "sdk/PluginHost.h"
#include "netiso/NetIsoLaunchProvider.h"
#include "diagnostics/DiagnosticsPlugin.h"

namespace OmniPlugins
{
enum BuiltinPlugin { PluginNetIso, PluginDiagnostics, BuiltinPluginCount };

inline const PluginDescriptor *BuiltInPlugins()
{
    static const PluginDescriptor descriptors[BuiltinPluginCount] = {
        { PluginSdkVersion, sizeof(PluginDescriptor), "netiso", "Network games (NetISO)",
          "Launch existing network tiles. Requires a working NetISO driver and PC server.",
          "plugin-netiso: ", false, ClaimsNetIso, NetIsoProvider, 0 },
        { PluginSdkVersion, sizeof(PluginDescriptor), "diagnostics", "SDK diagnostics",
          "Run a safe SDK check. Does not write files or load kernel modules.",
          "plugin-diagnostics: ", false, 0, 0, CheckSdk }
    };
    return descriptors;
}

struct PluginState
{
    bool enabled[BuiltinPluginCount];
    PluginState()
    {
        const PluginDescriptor *d = BuiltInPlugins();
        for (int i = 0; i < BuiltinPluginCount; ++i)
            enabled[i] = ValidDescriptor(d[i]) && d[i].enabledByDefault;
    }
};

inline bool SetEnabled(PluginState &state, int index, const char *value)
{
    if (index < 0 || index >= BuiltinPluginCount) return false;
    const PluginDescriptor &d = BuiltInPlugins()[index];
    if (!ValidDescriptor(d)) return false;
    state.enabled[index] = ReadEnabledSetting(d, value);
    return true;
}

inline LaunchPlan ResolveBuiltInLaunch(const Request &request, const Services &services,
                                     const PluginState &state)
{
    return ResolveManagedLaunch(request, services, BuiltInPlugins(), state.enabled, BuiltinPluginCount);
}
}
#endif
