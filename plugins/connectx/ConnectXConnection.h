// SPDX-License-Identifier: AGPL-3.0-only
// Omni360 fork: ConnectX connection settings, validation and state model.
// Header-only C++03, shared by the dashboard and the host tests.
// The password is never stored in this structure or written to a log.
#ifndef OMNI_PLUGIN_CONNECTX_CONNECTION_H
#define OMNI_PLUGIN_CONNECTX_CONNECTION_H

#include "../sdk/LaunchProvider.h"
#include <stdio.h>

namespace OmniPlugins
{
enum ConnectXState
{
    ConnectXDisconnected = 0,
    ConnectXConnecting,
    ConnectXConnected,
    ConnectXStateError
};

enum ConnectXError
{
    CXErrorNone = 0,
    CXErrorServerRequired,
    CXErrorServerInvalid,
    CXErrorShareRequired,
    CXErrorShareInvalid,
    CXErrorUsernameInvalid,
    CXErrorPasswordInvalid,
    CXErrorServerUnreachable,
    CXErrorMountUnavailable,
    CXErrorVerifyFailed,
    CXErrorBusy,
    CXErrorCancelled
};

inline const char *ConnectXStateText(int state)
{
    switch (state)
    {
    case ConnectXDisconnected: return "Disconnected";
    case ConnectXConnecting: return "Connecting";
    case ConnectXConnected: return "Connected";
    case ConnectXStateError: return "Error";
    default: return "Disconnected";
    }
}

inline const char *ConnectXErrorText(ConnectXError error)
{
    switch (error)
    {
    case CXErrorNone: return "";
    case CXErrorServerRequired: return "Enter the PC address or computer name first.";
    case CXErrorServerInvalid:
        return "Enter a private IPv4 address (192.168.x.x, 10.x.x.x, 172.16-31.x.x) or a 1-15 character computer name (letters, digits, hyphen).";
    case CXErrorShareRequired: return "Enter the shared folder name first.";
    case CXErrorShareInvalid:
        return "Share name must be 1-80 characters: letters, digits, space, dot, underscore, hyphen or $. No slash or trailing dot.";
    case CXErrorUsernameInvalid:
        return "Username may be up to 80 printable characters (DOMAIN\\user or user@domain is allowed).";
    case CXErrorPasswordInvalid:
        return "Password may be up to 127 printable characters; control characters are not accepted.";
    case CXErrorServerUnreachable:
        return "The PC did not answer on TCP port 445. Check the IP address, that the PC is on the same network, that the share exists, and that Windows Firewall allows File and Printer Sharing.";
    case CXErrorMountUnavailable:
        return "The PC answered, but this build cannot mount ConX:. The native ConnectX mount API is not available in Omni yet: connectx.xex exports no call that accepts server, share, username or password, and its required host callback tables are undocumented. No share was mounted.";
    case CXErrorVerifyFailed:
        return "The connection was started but ConX: is not readable. The share was not mounted.";
    case CXErrorBusy: return "A connection attempt is already running. Select Disconnect first, then try again.";
    case CXErrorCancelled: return "The connection attempt was cancelled.";
    default: return "Unknown ConnectX error.";
    }
}

// Returns "host" after trimming spaces and upper-casing a NetBIOS computer
// name (Windows SMB1 names are case-insensitive; the SMB1 NetBIOS form is
// traditionally upper case). IPv4 numbers are left as typed.
inline bool NormalizeConnectXServer(const char *in, char *out, size_t capacity)
{
    if (!out || capacity == 0)
        return false;
    out[0] = '\0';
    if (!in)
        return false;
    while (*in == ' ' || *in == '\t')
        ++in;
    size_t n = 0;
    while (in[n] != '\0' && in[n] != ' ' && in[n] != '\t' && in[n] != '\r' && in[n] != '\n')
        ++n;
    if (n == 0 || n >= capacity)
        return false;
    for (size_t i = 0; i < n; ++i)
    {
        unsigned char c = (unsigned char)in[i];
        if (c < 32 || c > 126)
            return false;
        if (c >= 'a' && c <= 'z')
            c = (unsigned char)(c - 'a' + 'A');
        out[i] = (char)c;
    }
    out[n] = '\0';
    return true;
}

// Private IPv4 or a NetBIOS/SMB computer name of 1-15 characters.
inline bool ValidConnectXServer(const char *server)
{
    if (!server || !*server)
        return false;
    if (PrivateIPv4(server))
        return true;
    size_t n = strlen(server);
    if (n < 1 || n > 15)
        return false;
    if (server[0] == '-' || server[n - 1] == '-')
        return false;
    for (size_t i = 0; i < n; ++i)
    {
        const char c = server[i];
        const bool letter = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        const bool digit = c >= '0' && c <= '9';
        if (!letter && !digit && c != '-')
            return false;
    }
    return true;
}

inline bool ValidConnectXShare(const char *share)
{
    if (!share || !*share)
        return false;
    size_t n = strlen(share);
    if (n > 80)
        return false;
    if (share[n - 1] == '.' || share[n - 1] == ' ')
        return false;
    for (size_t i = 0; i < n; ++i)
    {
        const unsigned char c = (unsigned char)share[i];
        if (c < 32 || c == '\\' || c == '/' || c == ':' || c == '*' || c == '?' ||
            c == '"' || c == '<' || c == '>' || c == '|')
            return false;
    }
    return true;
}

inline bool ValidConnectXUsername(const char *user)
{
    if (!user || !*user)
        return true; // optional; Windows 11 normally rejects blank guest auth
    size_t n = strlen(user);
    if (n > 80)
        return false;
    for (size_t i = 0; i < n; ++i)
    {
        const unsigned char c = (unsigned char)user[i];
        if (c < 32 || c > 126)
            return false;
    }
    return true;
}

inline bool ValidConnectXPassword(const char *password)
{
    if (!password || !*password)
        return true; // may be needed for a passwordless share
    size_t n = strlen(password);
    if (n > 127)
        return false;
    for (size_t i = 0; i < n; ++i)
    {
        const unsigned char c = (unsigned char)password[i];
        if (c < 32 || c > 126)
            return false;
    }
    return true;
}

inline ConnectXError ValidateConnectXConnection(const char *server, const char *share,
                                                const char *user, const char *password)
{
    if (!server || !*server)
        return CXErrorServerRequired;
    if (!ValidConnectXServer(server))
        return CXErrorServerInvalid;
    if (!share || !*share)
        return CXErrorShareRequired;
    if (!ValidConnectXShare(share))
        return CXErrorShareInvalid;
    if (!ValidConnectXUsername(user))
        return CXErrorUsernameInvalid;
    if (!ValidConnectXPassword(password))
        return CXErrorPasswordInvalid;
    return CXErrorNone;
}

// "\\SERVER\Share", the UNC form the ConnectX WNet layer expects. Never the
// local alias: a caller cannot ask Omni to pass an arbitrary path.
inline bool ConnectXRemoteName(const char *server, const char *share, char *out, size_t capacity)
{
    if (!out || capacity == 0)
        return false;
    out[0] = '\0';
    if (ValidateConnectXConnection(server, share, "", "") != CXErrorNone)
        return false;
    const int n = _snprintf(out, capacity, "\\\\%s\\%s", server, share);
    if (n < 0 || (size_t)n >= capacity)
    {
        out[0] = '\0';
        return false;
    }
    return true;
}

// A masked label for the password row. Never returns the password itself.
inline void ConnectXPasswordLabel(const char *password, char *out, size_t capacity)
{
    if (!out || capacity == 0)
        return;
    if (!password || !*password)
    {
        _snprintf(out, capacity, "Not set");
        out[capacity - 1] = '\0';
        return;
    }
    size_t n = strlen(password);
    if (n > 8)
        n = 8;
    size_t at = 0;
    for (size_t i = 0; i < n && at + 1 < capacity; ++i)
        out[at++] = '*';
    out[at] = '\0';
}

// The connection state machine. A result for an older generation is ignored,
// so a slow TCP answer or a disconnected request cannot revive a stale state.
struct ConnectXConnection
{
    ConnectXState state;
    ConnectXError error;
    unsigned long generation;

    ConnectXConnection() : state(ConnectXDisconnected), error(CXErrorNone), generation(0) {}

    unsigned long Begin()
    {
        ++generation;
        state = ConnectXConnecting;
        error = CXErrorNone;
        return generation;
    }

    bool Complete(unsigned long ticket)
    {
        if (ticket != generation || state != ConnectXConnecting)
            return false;
        state = ConnectXConnected;
        error = CXErrorNone;
        return true;
    }

    bool Fail(unsigned long ticket, ConnectXError failure)
    {
        if (ticket != generation || state != ConnectXConnecting)
            return false;
        state = ConnectXStateError;
        error = failure;
        return true;
    }

    bool IsConnecting(unsigned long ticket) const
    {
        return ticket == generation && state == ConnectXConnecting;
    }

    void Disconnect()
    {
        ++generation;
        state = ConnectXDisconnected;
        error = CXErrorNone;
    }

    void Cancel()
    {
        ++generation;
        state = ConnectXDisconnected;
        error = CXErrorNone;
    }
};
}
#endif
