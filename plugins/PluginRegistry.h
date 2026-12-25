// SPDX-License-Identifier: AGPL-3.0-only
// Plugin host registry. The core Omni360 dashboard compiles no plugins: plugin
// source lives in kidseib/omni360-community-plugins and plugin records come
// from catalog sources added by the user (Settings > Plugins). A build that
// embeds trusted provider code can still register a descriptor at runtime.
#ifndef OMNI_PLUGIN_REGISTRY_H
#define OMNI_PLUGIN_REGISTRY_H
#include "sdk/PluginHost.h"

namespace OmniPlugins
{
enum
{
    MaxPlugins = 8,
    MaxPluginDescriptors = 8,
    PluginVersionCapacity = 24,
    PluginIdCapacity = 24,
    PluginNameCapacity = 64,
    PluginDescriptionCapacity = 160
};

// Compiled, trusted descriptors registered by an embedding build. The core
// registers none.
inline PluginDescriptor *DescriptorTable()
{
    static PluginDescriptor table[MaxPluginDescriptors];
    return table;
}

inline int &DescriptorCount()
{
    static int count = 0;
    return count;
}

inline bool RegisterPluginDescriptor(const PluginDescriptor &d)
{
    if (!ValidDescriptor(d) || DescriptorCount() >= MaxPluginDescriptors)
        return false;
    for (int i = 0; i < DescriptorCount(); ++i)
        if (strcmp(DescriptorTable()[i].id, d.id) == 0)
            return false;
    DescriptorTable()[DescriptorCount()++] = d;
    return true;
}

inline void ClearPluginDescriptors()
{
    DescriptorCount() = 0;
}

inline const PluginDescriptor *BuiltInPlugins()
{
    return DescriptorTable();
}

inline int BuiltInPluginCount()
{
    return DescriptorCount();
}

// One plugin record known to this console. Records are created from settings
// keys and catalog offers; they carry no executable code.
struct PluginRecord
{
    char id[PluginIdCapacity];
    char name[PluginNameCapacity];
    char description[PluginDescriptionCapacity];
    char version[PluginVersionCapacity];
    bool installed;
    bool enabled;
    bool community;
};

struct PluginState
{
    int count;
    PluginRecord plugins[MaxPlugins];
    PluginState() : count(0) {}
};

enum PluginAction { InstallPlugin, EnablePlugin, DisablePlugin, UninstallPlugin, InstallCommunityPlugin, UpdatePlugin };
enum { DefaultPluginVersion = 0 }; // marker: use "1.0.0"

inline bool ValidPluginId(const char *id)
{
    if (!id || !*id) return false;
    const size_t n = strlen(id);
    if (n >= PluginIdCapacity) return false;
    for (size_t i = 0; i < n; ++i)
    {
        const char c = id[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_'))
            return false;
    }
    return true;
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

inline int FindPlugin(const PluginState &state, const char *id)
{
    if (!id) return -1;
    for (int i = 0; i < state.count; ++i)
        if (strcmp(state.plugins[i].id, id) == 0)
            return i;
    return -1;
}

inline bool ValidPluginIndex(const PluginState &state, int index)
{
    return index >= 0 && index < state.count && ValidPluginId(state.plugins[index].id);
}

inline int AddPlugin(PluginState &state, const char *id, const char *name = 0,
                     const char *description = 0, const char *version = 0)
{
    if (!ValidPluginId(id)) return -1;
    const int existing = FindPlugin(state, id);
    if (existing >= 0)
    {
        PluginRecord &r = state.plugins[existing];
        if (name && *name) { strncpy(r.name, name, sizeof(r.name) - 1); r.name[sizeof(r.name) - 1] = '\0'; }
        if (description) { strncpy(r.description, description, sizeof(r.description) - 1); r.description[sizeof(r.description) - 1] = '\0'; }
        return existing;
    }
    if (state.count >= MaxPlugins) return -1;
    PluginRecord &r = state.plugins[state.count];
    memset(&r, 0, sizeof(r));
    strcpy(r.id, id);
    strncpy(r.name, name && *name ? name : id, sizeof(r.name) - 1);
    if (description) strncpy(r.description, description, sizeof(r.description) - 1);
    strcpy(r.version, version && ValidPluginVersion(version) ? version : "1.0.0");
    r.installed = r.enabled = r.community = false;
    return state.count++;
}

// "plugin-<id>: " in settings.txt
inline void PluginSettingKey(const char *id, char *out, size_t capacity)
{
    out[0] = '\0';
    if (!id || !capacity) return;
    if (strlen(id) + strlen("plugin-: ") + 1 > capacity) return;
    strcpy(out, "plugin-");
    strcat(out, id);
    strcat(out, ": ");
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
    if (!ValidPluginIndex(state, index)) return false;
    const bool on = value && (strcmp(value, "yes") == 0 ||
        strcmp(value, "on") == 0 || strcmp(value, "1") == 0 || strcmp(value, "community-on") == 0);
    const bool off = value && (strcmp(value, "off") == 0 || strcmp(value, "community-off") == 0);
    PluginRecord &r = state.plugins[index];
    r.community = value && (strcmp(value, "community-on") == 0 || strcmp(value, "community-off") == 0);
    r.installed = on || off;
    r.enabled = on;
    return true;
}

typedef bool (*ReadPluginSetting)(const char *key, char *out, size_t outSize);
typedef bool (*WritePluginSetting)(const char *key, const char *value);

// Loads install state for the records already in state. Records come from the
// settings keys on disk (the caller adds them) and from catalog offers.
inline void LoadPluginSettings(PluginState &state, ReadPluginSetting read)
{
    for (int i = 0; i < state.count; ++i)
    {
        PluginRecord &r = state.plugins[i];
        r.installed = r.enabled = r.community = false;
        if (!ValidPluginVersion(r.version)) strcpy(r.version, "1.0.0");
        if (!read) continue;
        char key[64], value[32];
        PluginSettingKey(r.id, key, sizeof(key));
        value[0] = '\0';
        if (key[0] && read(key, value, sizeof(value)))
        {
            value[sizeof(value) - 1] = '\0';
            SetEnabled(state, i, value);
        }
        char versionKey[80], version[PluginVersionCapacity];
        PluginVersionKey(key, versionKey, sizeof(versionKey));
        version[0] = '\0';
        if (r.installed && versionKey[0] && read(versionKey, version, sizeof(version)))
        {
            version[sizeof(version) - 1] = '\0';
            if (ValidPluginVersion(version))
                strcpy(r.version, version);
        }
    }
}

// Keep the legacy yes/off values for rollback to earlier previews. An
// uninstalled plugin writes "not-installed". Write just one key and commit
// in-memory only on success.
inline bool SavePluginEnabled(const PluginState &state, int index, WritePluginSetting write)
{
    if (!ValidPluginIndex(state, index) || !state.plugins[index].installed || !write) return false;
    char key[64];
    PluginSettingKey(state.plugins[index].id, key, sizeof(key));
    const PluginRecord &r = state.plugins[index];
    return key[0] && write(key, r.community ?
        (r.enabled ? "community-on" : "community-off") : (r.enabled ? "yes" : "off"));
}

inline bool SavePluginVersion(const PluginState &state, int index, const char *version, WritePluginSetting write)
{
    if (!ValidPluginIndex(state, index) || !write || !ValidPluginVersion(version)) return false;
    char key[64], versionKey[80];
    PluginSettingKey(state.plugins[index].id, key, sizeof(key));
    PluginVersionKey(key, versionKey, sizeof(versionKey));
    return versionKey[0] && write(versionKey, version);
}

// version is the catalog offer's version for InstallCommunityPlugin and
// UpdatePlugin; when omitted, the record's current version or "1.0.0" is used.
inline bool ApplyPluginAction(PluginState &state, int index, PluginAction action, WritePluginSetting write,
                              bool allowCommunity = false, const char *version = 0)
{
    if (!ValidPluginIndex(state, index) || !write) return false;
    // No bundled plugins are offered, so a local install is always refused.
    if (action == InstallPlugin) return false;
    const PluginRecord &current = state.plugins[index];
    if (!allowCommunity && (action == InstallCommunityPlugin || action == UpdatePlugin ||
        (action == EnablePlugin && current.community)))
        return false;
    PluginState next = state;
    char nextVersion[PluginVersionCapacity];
    strcpy(nextVersion, version && ValidPluginVersion(version) ? version : current.version);
    switch (action)
    {
    case InstallCommunityPlugin:
        if (next.plugins[index].installed) return false;
        next.plugins[index].installed = true;
        next.plugins[index].enabled = false;
        next.plugins[index].community = true;
        strcpy(next.plugins[index].version, nextVersion);
        break;
    case UpdatePlugin:
        if (!next.plugins[index].installed || strcmp(next.plugins[index].version, nextVersion) == 0) return false;
        strcpy(next.plugins[index].version, nextVersion);
        break;
    case EnablePlugin:
        if (!next.plugins[index].installed || next.plugins[index].enabled) return false;
        next.plugins[index].enabled = true;
        break;
    case DisablePlugin:
        if (!next.plugins[index].installed || !next.plugins[index].enabled) return false;
        next.plugins[index].enabled = false;
        break;
    case UninstallPlugin:
        if (!next.plugins[index].installed || next.plugins[index].enabled) return false;
        next.plugins[index].installed = false;
        next.plugins[index].enabled = false;
        next.plugins[index].community = false;
        strcpy(next.plugins[index].version, "1.0.0");
        break;
    default: return false;
    }
    if (action == InstallCommunityPlugin || action == UpdatePlugin)
    {
        if (!SavePluginVersion(next, index, next.plugins[index].version, write)) return false;
    }
    if (action != UpdatePlugin)
    {
        char key[64];
        PluginSettingKey(next.plugins[index].id, key, sizeof(key));
        const PluginRecord &r = next.plugins[index];
        const char *value = !r.installed ? "not-installed" : r.community ?
            (r.enabled ? "community-on" : "community-off") : (r.enabled ? "yes" : "off");
        if (!key[0] || !write(key, value)) return false;
    }
    state = next;
    return true;
}

inline void MaskCommunityPlugins(PluginState &state, bool allowed)
{
    if (!allowed)
        for (int i = 0; i < state.count; ++i)
            if (state.plugins[i].community) state.plugins[i].enabled = false;
}

// Resolves a launch through the compiled descriptors registered in this
// build. A descriptor is active only when its plugin record is installed and
// enabled. With no registered descriptors (the core build) every folder is
// unclaimed and ordinary launch rules apply.
inline LaunchPlan ResolveBuiltInLaunch(const Request &request, const Services &services,
                                       const PluginState &state)
{
    const int count = DescriptorCount();
    bool active[MaxPluginDescriptors];
    for (int i = 0; i < count; ++i)
    {
        const int record = FindPlugin(state, DescriptorTable()[i].id);
        active[i] = record >= 0 && state.plugins[record].installed && state.plugins[record].enabled;
    }
    return ResolveManagedLaunch(request, services, DescriptorTable(), active, (size_t)count);
}
}
#endif
