// SPDX-License-Identifier: AGPL-3.0-only
// Xbox side of OmniConnectXHost.xex: find the boot host module by name, get
// export ordinal 1 (OmniCxGetChannel), send one request and wait for the
// response with a timeout. The portable protocol and plain messages live in
// ConnectXHostClient.h so host-side tests can run them with a fake host.
#include "ConnectXHostClient.h"

#ifdef _XBOX
#include <xtl.h>
#else
#include <windows.h>
#endif

extern "C" LONG XexGetModuleHandle(PSZ moduleName, PHANDLE outHandle);
extern "C" LONG XexGetProcedureAddress(HANDLE module, DWORD ordinal, PVOID *outAddress);

namespace OmniPlugins
{
typedef OmniCxChannel *(*ConnectXHostGetChannelFn)(void);

static OmniCxChannel *ResolveConnectXHostChannel()
{
    HANDLE host = NULL;
    if (XexGetModuleHandle("OmniConnectXHost.xex", &host) < 0 || host == NULL)
        return NULL;
    PVOID address = NULL;
    if (XexGetProcedureAddress(host, 1, &address) < 0 || address == NULL)
        return NULL;
    ConnectXHostGetChannelFn getChannel = (ConnectXHostGetChannelFn)address;
    OmniCxChannel *ch = getChannel();
    if (!ConnectXHostChannelUsable(ch))
        return NULL;
    return ch;
}

static uint32_t ConnectXHostNow(void *)
{
    return (uint32_t)GetTickCount();
}

static void ConnectXHostSleep(void *, uint32_t ms)
{
    Sleep(ms);
}

static ConnectXHostClock ConnectXHostDefaultClock()
{
    ConnectXHostClock clock;
    clock.context = NULL;
    clock.nowMs = ConnectXHostNow;
    clock.sleepMs = ConnectXHostSleep;
    return clock;
}

ConnectXHostOutcome ConnectXHostConnect(const char *server, const char *share,
                                        const char *user, const char *password)
{
    ConnectXHostOutcome out;
    const char *safeServer = server ? server : "";
    const char *safeShare = share ? share : "";
    const char *safeUser = user ? user : "";
    const char *safePass = password ? password : "";
    if (!ConnectXHostServerValid(safeServer) || !ConnectXHostShareValid(safeShare) ||
        !ConnectXHostUserValid(safeUser) || !ConnectXHostPasswordValid(safePass))
    {
        ConnectXHostSetOutcome(out, OCX_ERR_BAD_REQUEST, false,
                               ConnectXHostResultText(OCX_ERR_BAD_REQUEST));
        return out;
    }
    OmniCxChannel *ch = ResolveConnectXHostChannel();
    if (!ch)
    {
        ConnectXHostSetOutcome(out, ConnectXHostAbsent, false,
                               ConnectXHostResultText(ConnectXHostAbsent));
        return out;
    }
    if (!ConnectXHostChannelIdle(ch))
    {
        ConnectXHostSetOutcome(out, ConnectXHostBusy, false,
                               ConnectXHostResultText(ConnectXHostBusy));
        return out;
    }
    if (!ConnectXHostBuildRequest(ch, OCX_OP_CONNECT, safeServer, safeShare,
                                  safeUser, safePass))
    {
        ConnectXHostSetOutcome(out, ConnectXHostBadChannel, false,
                               ConnectXHostResultText(ConnectXHostBadChannel));
        return out;
    }
    const uint32_t seq = ch->reqSeq;
    ConnectXHostClock clock = ConnectXHostDefaultClock();
    const ConnectXHostWaitResult waited =
        ConnectXHostWaitResponse(ch, seq, clock, ConnectXHostRequestTimeoutMs);
    ConnectXHostClearSecrets(ch);
    if (waited == ConnectXHostWaitTimedOut)
        return ConnectXHostOutcomeFor(ConnectXHostTimeout);
    if (waited == ConnectXHostWaitBusy)
        return ConnectXHostOutcomeFor(ConnectXHostBusy);
    out = ConnectXHostInterpretConnect(ch, seq);
    ConnectXHostClearFields(ch);
    return out;
}

ConnectXHostOutcome ConnectXHostDisconnect()
{
    ConnectXHostOutcome out;
    OmniCxChannel *ch = ResolveConnectXHostChannel();
    if (!ch)
    {
        ConnectXHostSetOutcome(out, ConnectXHostAbsent, false,
                               ConnectXHostResultText(ConnectXHostAbsent));
        return out;
    }
    if (!ConnectXHostChannelIdle(ch))
    {
        ConnectXHostSetOutcome(out, ConnectXHostBusy, false,
                               ConnectXHostResultText(ConnectXHostBusy));
        return out;
    }
    if (!ConnectXHostBuildRequest(ch, OCX_OP_DISCONNECT, "", "", "", ""))
    {
        ConnectXHostSetOutcome(out, ConnectXHostBadChannel, false,
                               ConnectXHostResultText(ConnectXHostBadChannel));
        return out;
    }
    const uint32_t seq = ch->reqSeq;
    ConnectXHostClock clock = ConnectXHostDefaultClock();
    const ConnectXHostWaitResult waited =
        ConnectXHostWaitResponse(ch, seq, clock, ConnectXHostRequestTimeoutMs);
    if (waited == ConnectXHostWaitTimedOut)
        return ConnectXHostOutcomeFor(ConnectXHostTimeout);
    if (waited == ConnectXHostWaitBusy)
        return ConnectXHostOutcomeFor(ConnectXHostBusy);
    out = ConnectXHostInterpretDisconnect(ch, seq);
    ConnectXHostClearFields(ch);
    return out;
}

bool ConnectXHostQueryStatus(char *out, size_t outSize)
{
    if (!out || outSize == 0)
        return false;
    out[0] = '\0';
    OmniCxChannel *ch = ResolveConnectXHostChannel();
    if (!ch)
        return false;
    return ConnectXHostReadStatus(ch, out, outSize);
}
}
