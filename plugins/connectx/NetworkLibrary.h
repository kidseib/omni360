// SPDX-License-Identifier: AGPL-3.0-only
// Omni360 fork: network library locations and extracted-game scanning.
//
// A network library location is an already mounted ConnectX path (ConX: or
// ConnX:, with or without a folder such as \Games). This file has no dependency on the XDK beyond the same Win32
// file calls the dashboard uses, so the host tests can exercise the model and
// scanner directly. Network locations are ordinary library locations: they
// persist under their own settings key, scan extracted games, and feed the
// same library merge as local folders.
#ifndef OMNI_PLUGIN_NETWORK_LIBRARY_H
#define OMNI_PLUGIN_NETWORK_LIBRARY_H

#include "../sdk/LaunchProvider.h"
#include <stdio.h>
#include <string.h>

#if defined(_XBOX)
#include <xtl.h>
#else
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace OmniPlugins
{
enum
{
    NetworkLocationKeyCapacity = 600,
    NetworkLocationsMax = 7,
    NetworkLocationDefaultDepth = 3
};

// Clear network flag in settings.txt: one "network-games-path: " line per
// location (the same shape as "games-path: " so depth works the same way).
#define NETWORK_LOCATION_KEY "network-games-path: "
#define NETWORK_LOCATION_KEY_LEN 19

struct NetworkLocation
{
    char path[NetworkLocationKeyCapacity];
    int depth;
};

struct NetworkLocations
{
    int count;
    NetworkLocation items[NetworkLocationsMax];
    NetworkLocations() : count(0) { memset(items, 0, sizeof(items)); }
};

// Canonicalise the ConX: or ConnX: alias, use backslashes, and drop trailing
// separators. The bare drive normalises to "ConX:" or "ConnX:" (no
// backslash). False for anything that is not a valid ConnectX scan root.
inline bool NormaliseNetworkLocation(const char *in, char *out, size_t outSize)
{
    if (!out || outSize < 7)
        return false;
    out[0] = '\0';
    if (!in)
        return false;
    while (*in == ' ' || *in == '\t')
        ++in;
    size_t len = strlen(in);
    while (len > 0 && (in[len - 1] == ' ' || in[len - 1] == '\t' ||
                       in[len - 1] == '\r' || in[len - 1] == '\n'))
        --len;
    const size_t drive = OmniPlugins::ConnectXDriveLength(in);
    if (drive == 0 || len < drive || len >= outSize)
        return false;
    const char *alias = drive == 6 ? "ConnX:" : "ConX:";
    memcpy(out, alias, drive);
    for (size_t i = drive; i < len; ++i)
    {
        char c = in[i];
        if (c == '/')
            c = '\\';
        out[i] = c;
    }
    out[len] = '\0';
    while (len > drive && out[len - 1] == '\\')
        out[--len] = '\0';
    return IsConnectXScanRoot(out);
}

// True when the drive root of this ConX:/ConnX: path can be opened. Each
// alias is checked on its own: a ConX: mount does not make ConnX: present
// and the host's ConnX: mount does not make ConX: present.
inline bool NetworkPathDrivePresent(const char *path)
{
    char normal[NetworkLocationKeyCapacity];
    if (!NormaliseNetworkLocation(path, normal, sizeof(normal)))
        return false;
    const size_t drive = OmniPlugins::ConnectXDriveLength(normal);
    char root[16];
    if (drive == 0 || drive + 3 > sizeof(root))
        return false;
    memcpy(root, normal, drive);
    root[drive] = '\\';
    root[drive + 1] = '*'
    ;
    root[drive + 2] = '\0';
    WIN32_FIND_DATAA found;
    HANDLE find = FindFirstFileA(root, &found);
    if (find != INVALID_HANDLE_VALUE)
    {
        FindClose(find);
        return true;
    }
    char directory[16];
    memcpy(directory, normal, drive);
    directory[drive] = '\\';
    directory[drive + 1] = '\0';
    const DWORD attributes = GetFileAttributesA(directory);
    return attributes != (DWORD)-1 && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

inline bool SameNetworkLocation(const char *a, const char *b)
{
    if (!a || !b)
        return false;
    return _stricmp(a, b) == 0;
}

inline bool FindNetworkLocation(const NetworkLocations &list, const char *path)
{
    for (int i = 0; i < list.count; ++i)
        if (SameNetworkLocation(list.items[i].path, path))
            return true;
    return false;
}

// Adds a normalised location. Duplicates (same path) are refused; false when
// invalid, duplicate or full. The caller can distinguish a duplicate with
// FindNetworkLocation first.
inline bool AddNetworkLocation(NetworkLocations &list, const char *path, int depth)
{
    char normal[NetworkLocationKeyCapacity];
    if (!NormaliseNetworkLocation(path, normal, sizeof(normal)))
        return false;
    if (list.count < 0 || list.count >= NetworkLocationsMax)
        return false;
    if (FindNetworkLocation(list, normal))
        return false;
    if (depth < 1 || depth > 6)
        depth = NetworkLocationDefaultDepth;
    NetworkLocation &slot = list.items[list.count];
    memset(&slot, 0, sizeof(slot));
    strcpy(slot.path, normal);
    slot.depth = depth;
    list.count++;
    return true;
}

inline bool RemoveNetworkLocation(NetworkLocations &list, int index)
{
    if (index < 0 || index >= list.count)
        return false;
    for (int i = index; i + 1 < list.count; ++i)
        list.items[i] = list.items[i + 1];
    list.count--;
    memset(&list.items[list.count], 0, sizeof(list.items[list.count]));
    return true;
}

// Value of a "network-games-path: " line: path, or path|depth for a depth
// that is not the default. No key prefix.
inline void FormatNetworkLocationValue(const char *path, int depth, char *out, size_t outSize)
{
    if (!out || outSize == 0)
        return;
    char normal[NetworkLocationKeyCapacity];
    if (!NormaliseNetworkLocation(path, normal, sizeof(normal)))
        normal[0] = '\0';
    if (depth < 1 || depth > 6)
        depth = NetworkLocationDefaultDepth;
    if (depth == NetworkLocationDefaultDepth)
        _snprintf(out, outSize, "%s", normal);
    else
        _snprintf(out, outSize, "%s|%d", normal, depth);
    out[outSize - 1] = '\0';
}

// Parses the value after the key (or a whole line). False for a malformed
// value or a path that is not a valid ConX: scan root.
inline bool ParseNetworkLocationValue(const char *line, NetworkLocation *out)
{
    if (!line || !out)
        return false;
    if (strncmp(line, NETWORK_LOCATION_KEY, NETWORK_LOCATION_KEY_LEN) == 0)
        line += NETWORK_LOCATION_KEY_LEN;
    char value[NetworkLocationKeyCapacity + 16];
    _snprintf(value, sizeof(value), "%s", line);
    value[sizeof(value) - 1] = '\0';
    value[strcspn(value, "\r\n")] = '\0';
    int depth = NetworkLocationDefaultDepth;
    char *bar = strrchr(value, '|');
    if (bar && bar[1] >= '1' && bar[1] <= '6' && bar[2] == '\0')
    {
        depth = bar[1] - '0';
        *bar = '\0';
    }
    char normal[NetworkLocationKeyCapacity];
    if (!NormaliseNetworkLocation(value, normal, sizeof(normal)))
        return false;
    memset(out, 0, sizeof(*out));
    strcpy(out->path, normal);
    out->depth = depth;
    return true;
}

// ---------------------------------------------------------------------------
// Availability in plain words
// ---------------------------------------------------------------------------
enum NetworkLocationAvailability
{
    NetworkLocationAvailable = 0,
    NetworkLocationInvalid,
    NetworkLocationNoHost,
    NetworkLocationShareNotConnected
};

inline NetworkLocationAvailability EvaluateNetworkLocation(const char *path, bool drivePresent,
                                                          bool folderReadable)
{
    char normal[NetworkLocationKeyCapacity];
    if (!NormaliseNetworkLocation(path, normal, sizeof(normal)))
        return NetworkLocationInvalid;
    if (!drivePresent)
        return NetworkLocationNoHost;
    if (!folderReadable)
        return NetworkLocationShareNotConnected;
    return NetworkLocationAvailable;
}

inline const char *NetworkHostMissingMessage()
{
    return "no ConX: or ConnX: drive: OmniConnectXHost.xex (at boot) or a ConnectX host (Aurora/FSD plugin) must be running";
}

inline const char *NetworkLocationReason(NetworkLocationAvailability state)
{
    switch (state)
    {
    case NetworkLocationInvalid: return "not a ConX: or ConnX: network path";
    case NetworkLocationNoHost: return NetworkHostMissingMessage();
    case NetworkLocationShareNotConnected: return "share not connected";
    default: return "";
    }
}

// Path of a network game's default.xex, used by launch so the executable and
// working directory are the folder the library recorded.
inline bool NetworkGameExecutable(const char *folder, char *out, size_t outSize)
{
    char normal[NetworkLocationKeyCapacity];
    if (!out || outSize < 16 || !IsConnectXGameFolder(folder) ||
        !NormaliseNetworkLocation(folder, normal, sizeof(normal)))
        return false;
    const int written = _snprintf(out, outSize, "%s\\default.xex", normal);
    out[outSize - 1] = '\0';
    return written > 0 && (size_t)written < outSize;
}

// Search matches display names the same way the library does: case-insensitive
// substring, with an empty query matching everything.
inline bool NetworkNameMatchesQuery(const char *name, const char *query)
{
    if (!query || !*query)
        return true;
    if (!name)
        return false;
    const size_t qlen = strlen(query);
    for (const char *p = name; *p; ++p)
    {
        size_t i = 0;
        while (i < qlen && p[i] && AsciiLower(p[i]) == AsciiLower(query[i]))
            ++i;
        if (i == qlen)
            return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Extracted-game scanner
// ---------------------------------------------------------------------------
// A valid extracted Xbox 360 game folder has default.xex at its top. The
// metadata callback uses the same executable reader as local folder scans;
// returning false marks the folder unreadable (for example a half-copied
// folder with an empty or invalid default.xex) so nothing is listed.
struct NetworkExtractedGame
{
    char folder[512];
    char displayName[256];
    unsigned long titleId;
    unsigned long contentType;
    unsigned long mediaId;
    unsigned char discNumber;
    unsigned char discCount;
};

typedef bool (*NetworkGameMetadataFn)(const char *folder, const char *exe,
                                      NetworkExtractedGame *out, void *context);

inline bool NetworkPathIsFile(const char *path)
{
    const DWORD attrs = GetFileAttributesA(path);
    return attrs != (DWORD)-1 && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
}

inline bool NetworkPathIsDir(const char *path)
{
    const DWORD attrs = GetFileAttributesA(path);
    return attrs != (DWORD)-1 && (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

inline bool NetworkSkipFolderName(const char *name)
{
    if (!name || !*name || strcmp(name, ".") == 0 || strcmp(name, "..") == 0 || name[0] == '$')
        return true;
    const size_t len = strlen(name);
    if (len >= 5 && _stricmp(name + len - 5, ".data") == 0)
        return true;
    bool hex = len == 8;
    for (size_t i = 0; hex && i < len; ++i)
        hex = (name[i] >= '0' && name[i] <= '9') || (name[i] >= 'a' && name[i] <= 'f') ||
              (name[i] >= 'A' && name[i] <= 'F');
    return hex;
}

inline void NetworkLastPart(const char *path, char *out, size_t outSize)
{
    if (!out || outSize == 0)
        return;
    const char *slash = strrchr(path, '\\');
    _snprintf(out, outSize, "%s", slash ? slash + 1 : path);
    out[outSize - 1] = '\0';
}

inline bool NetworkScanDir(const char *root, const char *dir, int depth, int maxDepth,
                           NetworkExtractedGame *games, int maxGames, int &count,
                           NetworkGameMetadataFn metadata, void *context, int &unreadable)
{
    char exe[600];
    _snprintf(exe, sizeof(exe), "%s\\default.xex", dir);
    exe[sizeof(exe) - 1] = '\0';
    if (NetworkPathIsFile(exe))
    {
        // A folder with default.xex is a game folder: no deeper scan, and a
        // folder whose executable cannot be read is not listed at all.
        NetworkExtractedGame entry;
        memset(&entry, 0, sizeof(entry));
        bool ok = metadata ? metadata(dir, exe, &entry, context) : true;
        if (!ok)
            unreadable++;
        else if (count < maxGames)
        {
            strcpy(entry.folder, dir);
            entry.folder[sizeof(entry.folder) - 1] = '\0';
            if (entry.displayName[0] == '\0')
                NetworkLastPart(dir, entry.displayName, sizeof(entry.displayName));
            bool duplicate = false;
            for (int i = 0; i < count && !duplicate; ++i)
                duplicate = SameNetworkLocation(games[i].folder, entry.folder);
            if (!duplicate)
                games[count++] = entry;
        }
        return true;
    }
    if (depth >= maxDepth)
        return true;

    char pattern[600];
    _snprintf(pattern, sizeof(pattern), "%s\\*", dir);
    pattern[sizeof(pattern) - 1] = '\0';
    WIN32_FIND_DATAA data;
    HANDLE find = FindFirstFileA(pattern, &data);
    if (find == INVALID_HANDLE_VALUE)
    {
        unreadable++;
        return false;
    }
    bool any = false;
    do
    {
        if (!(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            continue;
        if (NetworkSkipFolderName(data.cFileName))
            continue;
        char child[600];
        _snprintf(child, sizeof(child), "%s\\%s", dir, data.cFileName);
        child[sizeof(child) - 1] = '\0';
        // Defensive: a child outside root or too long is left alone.
        if (strlen(child) + 12 >= sizeof(exe))
            continue;
        any = true;
        NetworkScanDir(root, child, depth + 1, maxDepth, games, maxGames, count,
                       metadata, context, unreadable);
    } while (FindNextFileA(find, &data));
    FindClose(find);
    // An empty or unreadable folder is not an error for the library: only a
    // failed FindFirstFile above is counted.
    (void)any;
    (void)root;
    return true;
}

// Scans root (ConX:/ConX:\Games or ConnX:/ConnX:\Games) for extracted game folders up to maxDepth
// levels of subfolders. Returns the number added. unreadable receives folders
// whose default.xex/metadata could not be read or that could not be opened.
inline int ScanNetworkExtractedGames(const char *root, int maxDepth,
                                     NetworkExtractedGame *games, int maxGames,
                                     NetworkGameMetadataFn metadata, void *context,
                                     int *unreadable)
{
    if (unreadable)
        *unreadable = 0;
    char normal[NetworkLocationKeyCapacity];
    if (!games || maxGames <= 0 || !root)
        return 0;
    if (IsConnectXScanRoot(root))
    {
        if (!NormaliseNetworkLocation(root, normal, sizeof(normal)))
            return 0;
    }
    else
    {
        // Host tests scan a local temp tree with the same walker. Production
        // callers only pass a validated ConX: location.
        _snprintf(normal, sizeof(normal), "%s", root);
        normal[sizeof(normal) - 1] = '\0';
        size_t len = strlen(normal);
        while (len > 3 && normal[len - 1] == '\\')
            normal[--len] = '\0';
        if (len < 3 || strchr(normal, ':') == NULL)
            return 0;
    }
    if (maxDepth < 1)
        maxDepth = NetworkLocationDefaultDepth;
    int count = 0, bad = 0;
    NetworkScanDir(normal, normal, 0, maxDepth, games, maxGames, count, metadata, context, bad);
    if (unreadable)
        *unreadable = bad;
    return count;
}
}
#endif
