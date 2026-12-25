// SPDX-License-Identifier: AGPL-3.0-only
// Omni360 fork: source-level launch provider contract, v2.
// This is NOT a native XEX ABI. Providers are compiled into the dashboard.
// The host owns all file launching; providers cannot supply executable paths.
#ifndef OMNI_PLUGIN_LAUNCH_PROVIDER_H
#define OMNI_PLUGIN_LAUNCH_PROVIDER_H

#include <stddef.h>
#include <string.h>

namespace OmniPlugins
{
enum { LaunchProviderVersion = 2, PathCapacity = 600 };

// Explicit provider identity. Local plugins use NetworkNone; a network
// provider names what kind of remote catalog it manages so the host can show
// offline state, keep its tiles out of local storage accounting and reject a
// descriptor/provider mismatch.
enum NetworkIdentity
{
    NetworkNone = 0,
    NetworkNetIso,
    NetworkConnectX,
    NetworkIdentityCount
};

enum Action
{
    NotHandled = 0,
    LaunchDefaultXex,
    BlockLaunch
};

struct Request
{
    const char *folder; // trusted, local library folder
};

struct Services
{
    bool (*isFile)(const char *path);
    // Optional reachability check for network providers. NULL means unknown:
    // the host has no address to probe yet, so the tile is treated as online.
    bool (*networkReachable)(unsigned networkIdentity);
};

struct Decision
{
    unsigned action;
    const char *reason; // static string for diagnostic log, or NULL
};

typedef Decision (*Prepare)(const Request &, const Services &);

struct LaunchProvider
{
    unsigned version;
    size_t size;
    const char *id; // unique, static, e.g. netiso
    Prepare prepare;
    unsigned networkIdentity; // NetworkIdentity; must match the descriptor
};

struct LaunchPlan
{
    Action action;
    const char *provider;
    const char *reason;
    char executable[PathCapacity];
    unsigned networkIdentity; // NetworkIdentity of the claiming provider
    bool offline;             // true only for a BlockLaunch caused by offline state
};

inline Decision Decide(unsigned action, const char *reason)
{
    Decision d = { action, reason };
    return d;
}

inline char AsciiLower(char c)
{
    return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c;
}

inline bool StartsWithNoCase(const char *s, const char *prefix)
{
    if (!s || !prefix)
        return false;
    while (*prefix)
    {
        if (!*s || AsciiLower(*s++) != AsciiLower(*prefix++))
            return false;
    }
    return true;
}

// Same permitted ranges as the PC bridge, typed in dashboard settings.
inline bool PrivateIPv4(const char *host)
{
    if (!host || !*host)
        return false;
    unsigned octets[4];
    for (int i = 0; i < 4; ++i)
    {
        unsigned value = 0, digits = 0;
        const char *start = host;
        while (*host >= '0' && *host <= '9')
        {
            if (++digits > 3)
                return false;
            value = value * 10 + (unsigned)(*host++ - '0');
        }
        if (!digits || value > 255 || (digits > 1 && *start == '0'))
            return false;
        octets[i] = value;
        if (i < 3)
        {
            if (*host != '.')
                return false;
            ++host;
        }
    }
    return *host == '\0' && (octets[0] == 10 ||
        (octets[0] == 172 && octets[1] >= 16 && octets[1] <= 31) ||
        (octets[0] == 192 && octets[1] == 168));
}

inline bool ValidNetworkIdentity(unsigned identity)
{
    return identity < NetworkIdentityCount;
}

// ConnectX mounts appear under two aliases: ConX: when Aurora/FSD or another
// existing host mounted the share, and ConnX: when OmniConnectXHost.xex did.
// Both are read-only network drives.
inline size_t ConnectXDriveLength(const char *path)
{
    if (StartsWithNoCase(path, "ConX:"))
        return 5;
    if (StartsWithNoCase(path, "ConnX:"))
        return 6;
    return 0;
}

// Only the console-owned local drives understood by Launch.cpp are allowed.
// Reject traversal, empty components and shell/device/wildcard syntax.
inline bool IsConnectXPath(const char *path)
{
    // Reserve the entire drive alias, including malformed paths, so a
    // disabled provider cannot be bypassed through the normal launcher.
    return ConnectXDriveLength(path) != 0;
}

inline bool ValidFolderComponents(const char *folder)
{
    if (!folder || strlen(folder) < 7 || strlen(folder) >= PathCapacity)
        return false;
    const char *colon = strchr(folder, ':');
    if (!colon || colon[1] != '\\' || colon == folder)
        return false;
    const char *component = colon + 2;
    if (!*component)
        return false;
    for (const char *p = component;; ++p)
    {
        const char c = *p;
        if (c == '\0' || c == '\\')
        {
            size_t n = (size_t)(p - component);
            if (n == 0 || (n == 1 && component[0] == '.') ||
                (n == 2 && component[0] == '.' && component[1] == '.') ||
                p[-1] == ' ' || p[-1] == '.')
                return false;
            if (c == '\0')
                return true;
            component = p + 1;
        }
        else if ((unsigned char)c < 32 || c == ':' || c == '/' ||
                 c == '*' || c == '?' || c == '"' || c == '<' ||
                 c == '>' || c == '|')
            return false;
    }
}

inline bool IsLocalFolder(const char *folder)
{
    return (StartsWithNoCase(folder, "Hdd1:\\") ||
            StartsWithNoCase(folder, "Usb0:\\") ||
            StartsWithNoCase(folder, "Usb1:\\") ||
            StartsWithNoCase(folder, "Usb2:\\")) && ValidFolderComponents(folder);
}

inline bool IsConnectXGameFolder(const char *folder)
{
    const size_t drive = ConnectXDriveLength(folder);
    return drive != 0 && folder[drive] == '\\' && ValidFolderComponents(folder);
}

// A scan root may be the bare mount as well as a subfolder.
inline bool IsConnectXScanRoot(const char *folder)
{
    if (!folder)
        return false;
    const size_t drive = ConnectXDriveLength(folder);
    if (!drive)
        return false;
    return IsConnectXGameFolder(folder) ||
        strlen(folder) == drive || (strlen(folder) == drive + 1 && folder[drive] == '\\');
}

// Build only validated read-only SMB directory and enumeration paths.
// Root can be ConX:, ConX:\, ConnX: or ConnX:\; no double separators or
// truncated paths.
inline bool ConnectXProbePaths(const char *root, char *directory, char *pattern, size_t capacity)
{
    if (!directory || !pattern || !capacity)
        return false;
    directory[0] = pattern[0] = '\0';
    if (!IsConnectXScanRoot(root))
        return false;
    const size_t n = strlen(root);
    const size_t drive = ConnectXDriveLength(root);
    const bool separator = root[n - 1] == '\\';
    const bool bare = n == drive;
    if (n + (separator ? 2 : 3) > capacity)
        return false;
    memcpy(directory, root, n + 1);
    if (bare)
    {
        directory[n] = '\\';
        directory[n + 1] = '\0';
    }
    memcpy(pattern, root, n);
    size_t at = n;
    if (!separator) pattern[at++] = '\\';
    pattern[at++] = '*';
    pattern[at] = '\0';
    return true;
}

inline bool ProviderChildFile(const char *folder, const char *leaf, char *out, size_t capacity,
                              unsigned identity)
{
    if (!out || !capacity)
        return false;
    out[0] = '\0';
    if (!(identity == NetworkConnectX ? IsConnectXGameFolder(folder) : IsLocalFolder(folder)) ||
        !leaf || !*leaf ||
        strcmp(leaf, ".") == 0 || strcmp(leaf, "..") == 0)
        return false;
    for (const char *p = leaf; *p; ++p)
    {
        if ((unsigned char)*p < 32 || strchr("\\/:*?\"<>|", *p))
            return false;
    }
    size_t folderLen = strlen(folder), leafLen = strlen(leaf);
    if (leaf[leafLen - 1] == ' ' || leaf[leafLen - 1] == '.' ||
        folderLen + leafLen + 2 > capacity)
        return false;
    memcpy(out, folder, folderLen);
    out[folderLen] = '\\';
    memcpy(out + folderLen + 1, leaf, leafLen + 1);
    return true;
}

inline bool ChildFile(const char *folder, const char *leaf, char *out, size_t capacity)
{
    return ProviderChildFile(folder, leaf, out, capacity, NetworkNone);
}

inline LaunchPlan ResolveLaunch(const Request &request, const Services &services,
                                const LaunchProvider *providers, size_t count)
{
    LaunchPlan plan;
    memset(&plan, 0, sizeof(plan));
    plan.action = NotHandled;
    if (!providers || !request.folder)
        return plan;

    for (size_t i = 0; i < count; ++i)
    {
        const LaunchProvider &p = providers[i];
        if (p.version != LaunchProviderVersion || p.size != sizeof(LaunchProvider) ||
            !p.id || !*p.id || !p.prepare || !ValidNetworkIdentity(p.networkIdentity))
            continue;
        const Decision decision = p.prepare(request, services);
        if (decision.action == NotHandled)
            continue;
        if (plan.provider)
        {
            plan.action = BlockLaunch;
            plan.reason = "multiple providers claimed the same folder";
            plan.executable[0] = '\0';
            return plan;
        }
        plan.provider = p.id;
        plan.reason = decision.reason;
        plan.action = decision.action == LaunchDefaultXex ? LaunchDefaultXex : BlockLaunch;
        plan.networkIdentity = p.networkIdentity;
        plan.offline = false;
    }
    if (plan.action == LaunchDefaultXex &&
        (!ProviderChildFile(request.folder, "default.xex", plan.executable, sizeof(plan.executable),
                            plan.networkIdentity) ||
         !services.isFile || !services.isFile(plan.executable)))
    {
        plan.action = BlockLaunch;
        plan.reason = plan.networkIdentity == NetworkConnectX ?
            "ConnectX default.xex is missing or unreadable." : "local default.xex is missing or invalid";
        plan.executable[0] = '\0';
    }
    return plan;
}
}
#endif
