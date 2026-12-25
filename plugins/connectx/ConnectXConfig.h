// SPDX-License-Identifier: AGPL-3.0-only
// Portable ConnectX connection settings. No XDK calls and no storage of
// secrets here: server, share, folder and username may be saved in
// settings.txt; the password stays in session memory only.
#ifndef OMNI_PLUGIN_CONNECTX_CONFIG_H
#define OMNI_PLUGIN_CONNECTX_CONFIG_H
#include "../sdk/LaunchProvider.h"
#include <stdio.h>

namespace OmniPlugins
{
enum
{
    ConnectXServerCapacity = 16,
    ConnectXShareCapacity = 128,
    ConnectXUserCapacity = 64,
    ConnectXPasswordCapacity = 128
};

struct ConnectXConfig
{
    char server[ConnectXServerCapacity];
    char share[ConnectXShareCapacity];
    char user[ConnectXUserCapacity];
    char folder[PathCapacity];
    ConnectXConfig()
    {
        server[0] = share[0] = user[0] = folder[0] = '\0';
    }
};

// A private IPv4 address (for example 192.168.1.50) or a single DNS host
// name (for example ErrorPC). Public addresses and URLs are rejected.
inline bool ConnectXServerValid(const char *server)
{
    if (!server || !*server) return false;
    if (PrivateIPv4(server)) return true;
    const size_t n = strlen(server);
    if (n > 63) return false;
    bool onlyDigitsAndDots = true;
    int labelLength = 0;
    for (size_t i = 0; i < n; ++i)
    {
        const char c = server[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '.'))
            return false;
        if (c < '0' || c > '9')
            if (c != '.') onlyDigitsAndDots = false;
        if (c == '.' || c == '-')
        {
            if (i == 0 || server[i - 1] == '.' || server[i - 1] == '-') return false;
            if (c == '.') labelLength = 0;
        }
        if (c != '.') ++labelLength;
        if (labelLength > 63) return false;
    }
    if (server[n - 1] == '.' || server[n - 1] == '-') return false;
    if (onlyDigitsAndDots) return false; // a numeric address must pass PrivateIPv4
    return true;
}

inline bool ConnectXShareValid(const char *share)
{
    if (!share || !*share) return false;
    const size_t n = strlen(share);
    if (n > 63 || share[0] == ' ' || share[n - 1] == ' ') return false;
    if (strcmp(share, ".") == 0 || strcmp(share, "..") == 0) return false;
    for (size_t i = 0; i < n; ++i)
    {
        const unsigned char c = (unsigned char)share[i];
        if (c < 32 || c >= 127 || strchr("\\/:*?\"<>|", (char)c)) return false;
    }
    return true;
}

inline bool ConnectXUserValid(const char *user)
{
    if (!user || !*user) return false;
    const size_t n = strlen(user);
    if (n > 63) return false;
    for (size_t i = 0; i < n; ++i)
    {
        const unsigned char c = (unsigned char)user[i];
        if (c < 33 || c >= 127) return false;
    }
    return true;
}

inline bool ConnectXPasswordValid(const char *password)
{
    if (!password) return false;
    const size_t n = strlen(password);
    if (n > ConnectXPasswordCapacity - 1) return false;
    for (size_t i = 0; i < n; ++i)
    {
        const unsigned char c = (unsigned char)password[i];
        if (c < 32 || c >= 127) return false;
    }
    return true;
}

inline bool ConnectXConfigValid(const ConnectXConfig &config, const char *password,
                                char *reason, size_t reasonSize)
{
    const char *why = 0;
    if (!ConnectXServerValid(config.server)) why = "Set a private IPv4 address or PC host name (for example ErrorPC).";
    else if (!ConnectXShareValid(config.share)) why = "Set one share name without slashes (for example XboxGames).";
    else if (!ConnectXUserValid(config.user)) why = "Set a username without spaces (for example xbox).";
    else if (!ConnectXPasswordValid(password)) why = "The password is too long or has unsupported characters.";
    else if (!IsConnectXScanRoot(config.folder)) why = "Set the game folder to ConX: or a folder such as ConX:\\Games.";
    if (why)
    {
        if (reason && reasonSize)
        {
            _snprintf(reason, reasonSize, "%s", why);
            reason[reasonSize - 1] = '\0';
        }
        return false;
    }
    if (reason && reasonSize) reason[0] = '\0';
    return true;
}

// Display-only UNC form, for example \\ErrorPC\XboxGames. It is never used
// as a mount path or written to settings.
inline void ConnectXShareUnc(const ConnectXConfig &config, char *out, size_t size)
{
    if (!out || !size) return;
    _snprintf(out, size, "\\\\%.48s\\%.48s", config.server, config.share);
    out[size - 1] = '\0';
}
}
#endif
