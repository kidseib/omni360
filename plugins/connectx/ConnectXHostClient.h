// SPDX-License-Identifier: AGPL-3.0-only
// Omni360 side of the OmniConnectXHost.xex channel (portable part).
//
// The boot host owns the ConnectX module, writes the SMB config, creates
// \??\ConnX: and verifies ConnX:\Xbox360\System. This header validates the
// fields with the host's own limits, builds the UTF-16LE channel request,
// waits for the response with a timeout, and turns the host's result into
// plain words. No password is ever written to a file or a log.
//
// The XDK lookup (XexGetModuleHandle / XexGetProcedureAddress) lives in
// ConnectXHostClient.cpp, the same pattern Omni uses for launch.xex.
#ifndef OMNI_PLUGIN_CONNECTX_HOST_CLIENT_H
#define OMNI_PLUGIN_CONNECTX_HOST_CLIENT_H

#include "../../native/omni-connectx-host/OmniCxChannel.h"
#include "ConnectXConfig.h"
#include "NetworkLibrary.h"
#include <stdio.h>
#include <string.h>

namespace OmniPlugins
{
enum
{
    ConnectXHostRequestTimeoutMs = 15000,
    ConnectXHostPollMs = 10,
    // Client-side outcomes above the host's OCX_ERR_* range.
    ConnectXHostAbsent = 0x8F00,
    ConnectXHostTimeout = 0x8F01,
    ConnectXHostBusy = 0x8F02,
    ConnectXHostBadChannel = 0x8F03,
    ConnectXHostNotMounted = 0x8F04,
    ConnectXHostNotDisconnected = 0x8F05
};

struct ConnectXHostOutcome
{
    uint32_t code;
    bool success;
    char message[256];
};

inline void ConnectXHostSetOutcome(ConnectXHostOutcome &out, uint32_t code, bool success,
                                   const char *message)
{
    out.code = code;
    out.success = success;
    _snprintf(out.message, sizeof(out.message), "%s", message ? message : "");
    out.message[sizeof(out.message) - 1] = '\0';
}

// The host channel stores plain ASCII in UTF-16LE. Copy it back as single
// bytes for the dashboard's simple text UI.
inline void ConnectXHostDecodeStatus(const OmniCxChannel *ch, char *out, size_t outSize)
{
    if (!out || outSize == 0)
        return;
    out[0] = '\0';
    if (!ch)
        return;
    const uint16_t *src = (const uint16_t *)ch->status;
    size_t n = 0;
    for (size_t i = 0; i < 160 && n + 1 < outSize; ++i)
    {
        const uint16_t c = src[i];
        if (c == 0)
            break;
        out[n++] = (c >= 0x20 && c <= 0x7E) ? (char)c : '?';
    }
    out[n] = '\0';
}

// The host's result codes and client states in plain words. Host status text
// is not trusted alone; the code decides.
inline const char *ConnectXHostResultText(uint32_t code)
{
    switch (code)
    {
    case OCX_OK: return "";
    case OCX_ERR_NO_MODULE:
        return "ConnectX module not found. check Module= in Hdd1:\\OmniConnectXHost.ini and that connectx.xex exists.";
    case OCX_ERR_STARTUP:
        return "ConnectX network startup failed. The redirector did not start.";
    case OCX_ERR_CONFIG:
        return "Config write failed. The host could not save or write the SMB share setting. No share was mounted.";
    case OCX_ERR_LINK:
        return "Mount link failed. The host could not create ConnX:. No share was mounted.";
    case OCX_ERR_UNREACHABLE:
        return "ConnX:\\Xbox360\\System did not open. Check the PC is on and reachable, SMB1 is on, the share exists and the address, share and login are correct. No share was mounted.";
    case OCX_ERR_OTHER_HOST:
        return "Another ConnectX host already owns ConnX:. Omni left it alone.";
    case OCX_ERR_BAD_REQUEST:
        return "Host rejected the settings. Use ASCII only: server 1-15, share 1-127, user 0-63, password 0-14 characters, no TAB.";
    case OCX_ERR_AUTH:
        return "Wrong username or password. Check the Windows account and password.";
    case OCX_ERR_NOT_FOUND:
        return "Share or PC not found. Check the computer name and share name.";
    case OCX_ERR_ACCESS:
        return "Access denied. That Windows account cannot read the share.";
    case ConnectXHostAbsent:
        return "ConnectX host is not running. OmniConnectXHost.xex was not found. Omni could not find the boot host. Install and enable it, then reboot.";
    case ConnectXHostTimeout:
        return "ConnectX host timeout. The host did not answer in 15 seconds. No share was mounted. Check the PC and share, then try Disconnect.";
    case ConnectXHostBusy:
        return "ConnectX host is busy. Wait for the current request to finish, then try again.";
    case ConnectXHostBadChannel:
        return "ConnectX host is running but its channel is not ready. Check OmniConnectXHost.xex and reboot.";
    case ConnectXHostNotMounted:
        return "Host did not report the ConnX: mount as up. No share was mounted.";
    case ConnectXHostNotDisconnected:
        return "Host did not confirm the disconnect. The ConnX: mount may still be up. Try Disconnect again.";
    default:
        return "ConnectX host error. No share was mounted.";
    }
}

inline ConnectXHostOutcome ConnectXHostOutcomeFor(uint32_t code)
{
    ConnectXHostOutcome out;
    ConnectXHostSetOutcome(out, code, code == OCX_OK, ConnectXHostResultText(code));
    return out;
}

// Field limits from the host module parser (see OmniCxChannel.h):
//   server 1..15, share 1..127, user 0..63 (empty = Guest route),
//   password 0..14 (empty = Guest route), printable ASCII, no TAB.
inline bool ConnectXHostTextValid(const char *text, size_t minLen, size_t maxLen)
{
    if (!text)
        return false;
    const size_t n = strlen(text);
    if (n < minLen || n > maxLen)
        return false;
    for (size_t i = 0; i < n; ++i)
    {
        const unsigned char c = (unsigned char)text[i];
        if (c < 0x20 || c > 0x7E || c == '\t')
            return false;
    }
    return true;
}

inline bool ConnectXHostServerValid(const char *server)
{
    if (!ConnectXHostTextValid(server, 1, 15))
        return false;
    if (strchr(server, '\\') || strchr(server, '/') || strchr(server, ' '))
        return false;
    return ConnectXServerValid(server);
}

inline bool ConnectXHostShareValid(const char *share)
{
    if (!ConnectXHostTextValid(share, 1, 127))
        return false;
    if (share[0] == ' ' || share[strlen(share) - 1] == ' ' ||
        share[strlen(share) - 1] == '.')
        return false;
    if (strcmp(share, ".") == 0 || strcmp(share, "..") == 0)
        return false;
    for (size_t i = 0; share[i]; ++i)
        if (strchr("\\/:*?\"<>|", share[i]))
            return false;
    return true;
}

inline bool ConnectXHostUserValid(const char *user)
{
    return ConnectXHostTextValid(user, 0, 63);
}

inline bool ConnectXHostPasswordValid(const char *password)
{
    return ConnectXHostTextValid(password, 0, 14);
}

// Main Connect / settings validation. Unlike the older ConnectXConfigValid
// helper (kept for its existing tests), this accepts the Guest route
// (empty user and password) and enforces the host's 15/127/63/14 limits.
inline bool ConnectXHostConfigValid(const ConnectXConfig &config, const char *password,
                                    char *reason, size_t reasonSize)
{
    const char *why = 0;
    if (!config.server[0]) why = "Enter the PC address or computer name first.";
    else if (!ConnectXHostServerValid(config.server))
        why = "Server must be 1-15 ASCII characters: private IPv4 or computer name, no spaces, no slash.";
    else if (!config.share[0]) why = "Enter the share name first.";
    else if (!ConnectXHostShareValid(config.share))
        why = "Share name must be 1-127 ASCII characters: no slash, TAB or trailing dot.";
    else if (!ConnectXHostUserValid(config.user))
        why = "Username must be 0-63 ASCII characters (empty for a Guest share).";
    else if (!ConnectXHostPasswordValid(password))
        why = "Password must be 0-14 ASCII characters (empty for a Guest share).";
    else if (!IsConnectXScanRoot(config.folder))
        why = "Set the game folder to ConnX: or a folder such as ConnX:\\Games.";
    if (why)
    {
        if (reason && reasonSize)
        {
            _snprintf(reason, reasonSize, "%s", why);
            reason[reasonSize - 1] = '\0';
        }
        return false;
    }
    if (reason && reasonSize)
        reason[0] = '\0';
    return true;
}

inline bool ConnectXHostChannelUsable(const OmniCxChannel *ch)
{
    return ch && ch->version == OMNI_CX_CHANNEL_VERSION;
}

inline bool ConnectXHostChannelIdle(const OmniCxChannel *ch)
{
    return ch && ch->reqSeq == ch->rspSeq;
}

inline uint32_t ConnectXHostNextSeq(const OmniCxChannel *ch)
{
    return ch ? ch->reqSeq + 1 : 0;
}

inline void ConnectXHostClearFields(OmniCxChannel *ch)
{
    if (!ch)
        return;
    ch->serverLen = ch->shareLen = ch->userLen = ch->passLen = 0;
    memset((void *)ch->server, 0, sizeof(ch->server));
    memset((void *)ch->share, 0, sizeof(ch->share));
    memset((void *)ch->user, 0, sizeof(ch->user));
    memset((void *)ch->pass, 0, sizeof(ch->pass));
}

// Wipe the password copy in the channel after the host answered (or timed
// out). The host already zero-fills it after each operation.
inline void ConnectXHostClearSecrets(OmniCxChannel *ch)
{
    if (!ch)
        return;
    ch->passLen = 0;
    memset((void *)ch->pass, 0, sizeof(ch->pass));
}

inline void ConnectXHostWriteWide(uint16_t *dst, size_t capacity, const char *src)
{
    memset((void *)dst, 0, capacity * sizeof(uint16_t));
    if (!src)
        return;
    for (size_t i = 0; src[i] && i + 1 < capacity; ++i)
        dst[i] = (uint16_t)(unsigned char)src[i];
}

// Fill the channel and increment reqSeq as the last step. Returns false if
// the channel is not usable or (for Connect) the fields are invalid.
inline bool ConnectXHostBuildRequest(OmniCxChannel *ch, uint32_t op,
                                     const char *server, const char *share,
                                     const char *user, const char *password)
{
    if (!ConnectXHostChannelUsable(ch))
        return false;
    if (op == OCX_OP_CONNECT)
    {
        if (!ConnectXHostServerValid(server) || !ConnectXHostShareValid(share) ||
            !ConnectXHostUserValid(user) || !ConnectXHostPasswordValid(password))
            return false;
    }
    ConnectXHostClearFields(ch);
    ch->status[0] = 0;
    if (op == OCX_OP_CONNECT)
    {
        const size_t sl = strlen(server), hl = strlen(share);
        const size_t ul = strlen(user), pl = strlen(password);
        ConnectXHostWriteWide(ch->server, 64, server);
        ConnectXHostWriteWide(ch->share, 128, share);
        ConnectXHostWriteWide(ch->user, 64, user);
        memset((void *)ch->pass, 0, sizeof(ch->pass));
        for (size_t i = 0; i < pl; ++i)
        {
            ch->pass[i * 2] = (uint8_t)(unsigned char)password[i];
            ch->pass[i * 2 + 1] = 0;
        }
        ch->serverLen = (uint32_t)sl;
        ch->shareLen = (uint32_t)hl;
        ch->userLen = (uint32_t)ul;
        ch->passLen = (uint32_t)pl;
    }
    ch->reqOp = op;
    const uint32_t seq = ch->reqSeq + 1;
    ch->reqSeq = seq;
    return true;
}

enum ConnectXHostWaitResult
{
    ConnectXHostWaitAnswered = 0,
    ConnectXHostWaitTimedOut,
    ConnectXHostWaitBusy
};

// Clock hooks so host-side tests can drive the same wait loop with a fake
// clock and a fake host. On Xbox these call GetTickCount and Sleep.
struct ConnectXHostClock
{
    void *context;
    uint32_t (*nowMs)(void *context);
    void (*sleepMs)(void *context, uint32_t ms);
};

inline ConnectXHostWaitResult ConnectXHostWaitResponse(OmniCxChannel *ch, uint32_t seq,
                                                       const ConnectXHostClock &clock,
                                                       uint32_t timeoutMs)
{
    if (!ch || !clock.nowMs || !clock.sleepMs)
        return ConnectXHostWaitTimedOut;
    const uint32_t start = clock.nowMs(clock.context);
    for (;;)
    {
        if (ch->rspSeq == seq)
            return ConnectXHostWaitAnswered;
        if (ch->reqSeq != seq)
            return ConnectXHostWaitBusy;
        const uint32_t now = clock.nowMs(clock.context);
        if ((uint32_t)(now - start) >= timeoutMs)
            return ConnectXHostWaitTimedOut;
        clock.sleepMs(clock.context, ConnectXHostPollMs);
    }
}

// Interpret a completed Connect response. Success is reported ONLY when the
// host says the mount is up (state OCX_MOUNTED, lastResult OCX_OK).
inline ConnectXHostOutcome ConnectXHostInterpretConnect(const OmniCxChannel *ch,
                                                        uint32_t rspSeq)
{
    ConnectXHostOutcome out;
    if (!ConnectXHostChannelUsable(ch) || ch->rspSeq != rspSeq || ch->reqSeq != rspSeq)
    {
        ConnectXHostSetOutcome(out, ConnectXHostBadChannel, false,
                               ConnectXHostResultText(ConnectXHostBadChannel));
        return out;
    }
    if (ch->state == OCX_MOUNTED && ch->lastResult == OCX_OK)
    {
        char status[160];
        ConnectXHostDecodeStatus(ch, status, sizeof(status));
        if (!status[0])
            _snprintf(status, sizeof(status), "Connected. ConnX: is readable.");
        ConnectXHostSetOutcome(out, OCX_OK, true, status);
        return out;
    }
    uint32_t code = ch->lastResult;
    if (code == OCX_OK)
        code = ConnectXHostNotMounted;
    ConnectXHostSetOutcome(out, code, false, ConnectXHostResultText(code));
    return out;
}

// Interpret a completed Disconnect response. Success is reported ONLY when
// the host is idle and reported OK. The host deletes only its own ConnX: link.
inline ConnectXHostOutcome ConnectXHostInterpretDisconnect(const OmniCxChannel *ch,
                                                           uint32_t rspSeq)
{
    ConnectXHostOutcome out;
    if (!ConnectXHostChannelUsable(ch) || ch->rspSeq != rspSeq || ch->reqSeq != rspSeq)
    {
        ConnectXHostSetOutcome(out, ConnectXHostBadChannel, false,
                               ConnectXHostResultText(ConnectXHostBadChannel));
        return out;
    }
    if (ch->state == OCX_IDLE && ch->lastResult == OCX_OK)
    {
        char status[160];
        ConnectXHostDecodeStatus(ch, status, sizeof(status));
        if (!status[0])
            _snprintf(status, sizeof(status), "Disconnected.");
        ConnectXHostSetOutcome(out, OCX_OK, true, status);
        return out;
    }
    uint32_t code = ch->lastResult;
    if (code == OCX_OK)
        code = ConnectXHostNotDisconnected;
    ConnectXHostSetOutcome(out, code, false, ConnectXHostResultText(code));
    return out;
}

// Query the host status without sending a request (the host page is live in
// its own memory). Returns false when the host is not running or not usable.
inline bool ConnectXHostReadStatus(const OmniCxChannel *ch, char *out, size_t outSize)
{
    if (!out || outSize == 0)
        return false;
    out[0] = '\0';
    if (!ConnectXHostChannelUsable(ch))
        return false;
    ConnectXHostDecodeStatus(ch, out, outSize);
    return out[0] != '\0';
}

// Plain status line for the Settings screen: host status if running, else
// the no-host message.
inline void ConnectXHostStatusLine(const OmniCxChannel *ch, char *out, size_t outSize)
{
    if (!out || outSize == 0)
        return;
    char status[160];
    if (ConnectXHostReadStatus(ch, status, sizeof(status)))
        _snprintf(out, outSize, "Host: %.180s", status);
    else
        _snprintf(out, outSize, "Host not running. %.160s", NetworkHostMissingMessage());
    out[outSize - 1] = '\0';
}

// Xbox implementation (ConnectXHostClient.cpp): resolves the host export,
// sends the request, waits up to 15 seconds and clears the channel copies.
ConnectXHostOutcome ConnectXHostConnect(const char *server, const char *share,
                                        const char *user, const char *password);
ConnectXHostOutcome ConnectXHostDisconnect();
bool ConnectXHostQueryStatus(char *out, size_t outSize);
}
#endif
