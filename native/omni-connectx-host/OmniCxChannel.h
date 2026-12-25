// SPDX-License-Identifier: AGPL-3.0-only
// Shared-memory channel between Omni360 (title) and OmniConnectXHost.xex (boot component).
// Layout must stay in sync with Omni's ConnectX bridge code. No secrets are ever persisted
// by the host; the password is only in this page while a connect request is processed.
//
// Protocol (version 1):
//   1. Omni writes server/share/user/pass (UTF-16LE, NUL-terminated) and their lengths
//      (lengths are in UTF-16 code units, not bytes), clears status, writes reqOp,
//      then increments reqSeq and signals OMNI_CX_EVENT_REQ.
//   2. The host handles the operation, updates state/lastResult/lastDetail/status,
//      sets rspSeq = reqSeq (InterlockedExchange) and signals OMNI_CX_EVENT_RSP.
//   3. Omni waits until rspSeq == reqSeq (or times out). Request/response is serialised:
//      send a new request only after the previous response.
// The host zero-fills pass and passLen after every operation.
//
// Limits enforced by the host (from the module's own config parser):
//   server  <= 15 chars (NetBIOS limit, host uppercases a-z)
//   share   <= 127 chars (channel capacity; no TAB, printable ASCII only)
//   user    <= 63 chars (channel capacity; no TAB, printable ASCII only)
//   pass    <= 14 chars (module copies field 3 with a 0xF limit); may be empty
#ifndef OMNI_CX_CHANNEL_H
#define OMNI_CX_CHANNEL_H
#include <stdint.h>

#define OMNI_CX_CHANNEL_NAME   "OmniConnectXHost"
#define OMNI_CX_EVENT_REQ      "OmniConnectXReq"
#define OMNI_CX_EVENT_RSP      "OmniConnectXRsp"
#define OMNI_CX_CHANNEL_VERSION 1u

enum OmniCxState { OCX_IDLE = 0, OCX_STARTING = 1, OCX_MOUNTED = 2, OCX_FAILED = 3 };
enum OmniCxOp    { OCX_OP_CONNECT = 1, OCX_OP_DISCONNECT = 2, OCX_OP_STATUS = 3, OCX_OP_RESTORE = 4 };
enum OmniCxResult {
    OCX_OK = 0,
    OCX_ERR_NO_MODULE = 0x8001,     // connectx.xex not found / not loadable / ordinal 23 missing
    OCX_ERR_STARTUP = 0x8002,       // SmbStartup failed
    OCX_ERR_CONFIG = 0x8003,        // ExGet/ExSetXConfigSetting failed or restore failed
    OCX_ERR_LINK = 0x8004,          // ObCreateSymbolicLink failed
    OCX_ERR_UNREACHABLE = 0x8005,   // PC did not answer / drive does not open
    OCX_ERR_OTHER_HOST = 0x8006,    // another host already owns ConnX:
    OCX_ERR_BAD_REQUEST = 0x8007,   // missing or invalid field (too long, non-ASCII, TAB)
    OCX_ERR_CRED = 0x8008,          // not used by the host (kept for Omni)
    OCX_ERR_AUTH = 0x8009,          // wrong username or password, or no access
    OCX_ERR_NOT_FOUND = 0x800A,     // share or PC name not found
    OCX_ERR_ACCESS = 0x800B         // Windows account has no access to the share
};

// Fixed size, 0x1000 bytes total (fits one page). All strings UTF-16LE, zero padded.
typedef struct OmniCxChannel {
    uint32_t version;
    volatile uint32_t state;
    volatile uint32_t lastResult;
    volatile uint32_t lastDetail;  // raw code from the API that failed (NTSTATUS or Win32 error)
    volatile uint32_t reqSeq;
    volatile uint32_t rspSeq;
    volatile uint32_t reqOp;
    uint32_t serverLen, shareLen, userLen, passLen;
    uint16_t server[64];   // computer name (host uppercases a-z)
    uint16_t share[128];   // share name (no leading backslashes)
    uint16_t user[64];
    uint8_t  pass[128];    // UTF-16LE password, RAM only; host zero-fills after use
    uint16_t status[160];  // plain-words status for the Omni UI
    uint8_t  reserved[0x1000 - (7*4 + 4*4 + (64+128+64)*2 + 128 + 160*2)];
} OmniCxChannel;

#endif // OMNI_CX_CHANNEL_H
