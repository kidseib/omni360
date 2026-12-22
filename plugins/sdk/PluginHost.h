// SPDX-License-Identifier: AGPL-3.0-only
// Source-level extension SDK v1: metadata, enable policy, launch and diagnostics.
// Descriptors and callbacks are compiled-in trusted code, not a loadable XEX ABI.
#ifndef OMNI_PLUGIN_HOST_H
#define OMNI_PLUGIN_HOST_H
#include "LaunchProvider.h"

namespace OmniPlugins
{
enum { PluginSdkVersion = 1 };

typedef bool (*ClaimsFolder)(const Request &);
typedef LaunchProvider (*ProviderFactory)();

struct DiagnosticResult
{
    bool passed;
    const char *message; // static text, consumed synchronously by the host
};
typedef DiagnosticResult (*DiagnosticAction)();

struct PluginDescriptor
{
    unsigned version;
    size_t size;
    const char *id;
    const char *name;
    const char *description;
    const char *settingKey;
    bool enabledByDefault;
    ClaimsFolder claims;
    ProviderFactory launchProvider;
    DiagnosticAction diagnostic;
};

inline bool ValidDescriptor(const PluginDescriptor &d)
{
    return d.version == PluginSdkVersion && d.size == sizeof(PluginDescriptor) &&
           d.id && *d.id && d.name && *d.name && d.settingKey && *d.settingKey &&
           ((d.claims && d.launchProvider) || (!d.claims && !d.launchProvider)) &&
           (d.launchProvider || d.diagnostic);
}

inline bool ReadEnabledSetting(const PluginDescriptor &d, const char *value)
{
    if (!ValidDescriptor(d)) return false;
    if (!value || !*value) return d.enabledByDefault;
    return strcmp(value, "yes") == 0 || strcmp(value, "on") == 0 || strcmp(value, "1") == 0;
}

inline LaunchPlan EmptyPlan()
{
    LaunchPlan p;
    memset(&p, 0, sizeof(p));
    p.action = NotHandled;
    return p;
}

inline LaunchPlan BlockedPlan(const char *provider, const char *reason)
{
    LaunchPlan p = EmptyPlan();
    p.action = BlockLaunch;
    p.provider = provider;
    p.reason = reason;
    return p;
}

// Disabled providers still reserve their own folders: otherwise a normal
// executable fallback would silently run the very plugin that was disabled.
// No provider prepare callback is invoked for a disabled plugin.
inline LaunchPlan ResolveManagedLaunch(const Request &request, const Services &services,
                                      const PluginDescriptor *plugins, const bool *enabled, size_t count)
{
    if (!plugins || !enabled || !request.folder) return EmptyPlan();
    size_t selected = count;
    for (size_t i = 0; i < count; ++i)
    {
        const PluginDescriptor &d = plugins[i];
        if (!ValidDescriptor(d) || !d.claims || !d.claims(request)) continue;
        if (selected != count)
            return BlockedPlan(d.id, "multiple plugins claimed this folder");
        selected = i;
    }
    if (selected == count) return EmptyPlan();
    const PluginDescriptor &d = plugins[selected];
    if (!enabled[selected])
        return BlockedPlan(d.id, "Plugin disabled. Enable it in Settings > Plugins.");
    LaunchProvider p = d.launchProvider();
    if (p.version != LaunchProviderVersion || p.size != sizeof(LaunchProvider) ||
        !p.id || strcmp(p.id, d.id) != 0 || !p.prepare)
        return BlockedPlan(d.id, "Plugin has an incompatible launch-provider contract.");
    LaunchPlan plan = ResolveLaunch(request, services, &p, 1);
    if (plan.action == NotHandled)
        return BlockedPlan(d.id, "Plugin did not prepare its claimed folder.");
    return plan;
}

inline bool ManagedFolder(const Request &request, const PluginDescriptor *plugins, size_t count)
{
    if (!plugins || !request.folder) return false;
    for (size_t i = 0; i < count; ++i)
        if (ValidDescriptor(plugins[i]) && plugins[i].claims && plugins[i].claims(request))
            return true;
    return false;
}

inline DiagnosticResult RunDiagnostic(const PluginDescriptor &plugin, bool enabled)
{
    DiagnosticResult result = {false, "Plugin is disabled or has no compatible diagnostic action."};
    if (enabled && ValidDescriptor(plugin) && plugin.diagnostic) return plugin.diagnostic();
    return result;
}
}
#endif
