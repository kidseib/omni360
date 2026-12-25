// SPDX-License-Identifier: AGPL-3.0-only
// OmniConnectXHost.xex - boot component (DashLaunch plugin) for ConnectX on Omni360.
// Built with VS2010 + Xbox 360 XDK 2.0.21256.3 as a DLL-style XEX (DllMain entry),
// loaded by DashLaunch with XexLoadImage(path, 8, 0, NULL) from launch.ini [Plugins].
//
// BOOT-SAFETY RULE (pass 6, after the black screen at boot on Josh's console):
//   The DashLaunch plugin entry runs inside DashLaunch's boot-time plugin load, before
//   the dash exists. Nothing at load may block, spin, loop, wait, load another module,
//   or touch the network redirector.
//   DllMain does only: zero/init the channel page, one bounded log line, return TRUE.
//   No thread, no INI read, no XexLoadImage, no SmbStartup, no config, no link at boot.
//   All of that happens only AFTER Omni calls export 1 (OmniCxGetChannel) and then on
//   the worker thread it starts. Every loop in this file is bounded (the worker's poll
//   loop is a sleeping loop on a thread that exists only after Omni calls the export).
//
// Diagnostic log: Hdd1:\OmniConnectXHost.log (device path \Device\Harddisk0\Partition1\
// OmniConnectXHost.log). One open/write/close per line (so each line is flushed), no CRT
// buffering, file size bounded to 0x8000 bytes (rolled over when full). No usernames,
// passwords, computer names or share names are ever logged.
//
// What this host does (proven against Aurora 0x2B6D60 and the connectx module, FINDINGS pass 5):
//   1. Read its own INI (Hdd1:\OmniConnectXHost.ini) for Module=<path to connectx.xex>.
//   2. On Connect from Omni (shared channel page):
//        - save the current SMB user setting (category 3, index 0x10, 0x100 bytes) in RAM
//        - build the module's config string "<Computer>\<Share>\t<Username>\t<Password>\t"
//          (single-byte ANSI, TAB separators, trailing TAB) and write it with
//          ExSetXConfigSetting(3, 0x10, buf, 0x100)
//        - load connectx.xex if needed and call its export ordinal 23 (SmbStartup)
//        - create \??\ConnX: -> \Network\Smb with ObCreateSymbolicLink (only if not present)
//        - verify ConnX:\Xbox360\System opens (falls back to the share root ConnX:\)
//   3. On Disconnect: delete only the link this host created, restore the saved 0x100 bytes,
//      zero every copy of the password. The module stays loaded; foreign mounts are untouched.
//
// KNOWN LIMIT, stated plainly: the module has NO credential input other than field 3 of
// its NAND user setting (category 3, index 0x10). While connected, the password therefore
// sits in that setting, in plain ANSI bytes, exactly as Aurora writes it. It is never
// written to a file, never logged, wiped from RAM after use, and restored on disconnect.
// If the console loses power while connected, the setting still holds the password until
// the next connect -> disconnect (or a restore).
#include <xtl.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "OmniCxChannel.h"

typedef LONG NTSTATUS;
typedef struct _CX_STRING {
    USHORT Length;
    USHORT MaximumLength;
    PCHAR  Buffer;
} CX_STRING, *PCX_STRING;

extern "C" {
    NTSTATUS XexLoadImage(LPCSTR ImageName, DWORD LoadFlags, DWORD Version, PHANDLE ModuleHandle);
    NTSTATUS XexGetProcedureAddress(HANDLE Module, ULONG_PTR Ordinal, PVOID *Address);
    NTSTATUS ExGetXConfigSetting(DWORD Category, DWORD Setting, PVOID Buffer, DWORD Size, PDWORD ReturnedSize);
    NTSTATUS ExSetXConfigSetting(DWORD Category, DWORD Setting, PVOID Buffer, DWORD Size);
    NTSTATUS ObCreateSymbolicLink(PCX_STRING LinkName, PCX_STRING DeviceName);
    NTSTATUS ObDeleteSymbolicLink(PCX_STRING LinkName);
    VOID     RtlInitAnsiString(PCX_STRING Destination, LPCSTR Source);
}

#define CX_ORD_STARTUP      23        // SmbStartup, proven export ordinal (FINDINGS pass 1/4)
#define CX_CONFIG_CATEGORY  3u        // XCONFIG_USER_SMB
#define CX_CONFIG_SETTING   0x10u
#define CX_CONFIG_SIZE      0x100u
#define CX_MAX_SERVER       15u       // module parser: server capped at 0xF chars
#define CX_MAX_SHARE        127u      // channel capacity (module allows 0x100)
#define CX_MAX_USER         63u       // channel capacity (module allows 0x100)
#define CX_MAX_PASS         14u       // module parser copies field 3 with a 0xF limit
#define CX_LINK_NAME        "\\??\\ConnX:"
#define CX_DEVICE_NAME      "\\Network\\Smb"
// Explicit \?? paths for probes: a system thread resolves plain drive names under
// \System??, while titles resolve them under \??. The link is created in \??.
#define CX_PROBE_SYSTEM     "\\??\\ConnX:\\Xbox360\\System"
#define CX_PROBE_ROOT       "\\??\\ConnX:\\*"
#define CX_DEFAULT_MODULE   "\\Device\\Harddisk0\\Partition1\\Plugins\\connectx.xex"
#define CX_LOG_PATH         "\\Device\\Harddisk0\\Partition1\\OmniConnectXHost.log"
#define CX_LOG_MAX          0x8000u   // bounded log size: roll over when reached

typedef HRESULT (*PFN_SmbStartup)(void);

static HANDLE         g_hModule = NULL;
static PFN_SmbStartup g_pSmbStartup = NULL;
static uint32_t       g_moduleError = 0;
static OmniCxChannel  g_channel;
static OmniCxChannel *g_chan = NULL;
static volatile LONG  g_threadStarted = 0;
static uint8_t        g_savedConfig[CX_CONFIG_SIZE];
static bool           g_haveSaved = false;
static bool           g_configWritten = false;
static bool           g_linkCreated = false;
static bool           g_iniFound = false;
static char           g_iniPath[260] = "";
static char           g_modulePath[260] = CX_DEFAULT_MODULE;
static DWORD WINAPI   HostThread(LPVOID);

static void WipeBuffer(void *p, size_t n)
{
    volatile unsigned char *q = (volatile unsigned char *)p;
    while (n--) *q++ = 0;
}

static void CopyText(char *dst, size_t cap, const char *src)
{
    if (cap == 0) return;
    size_t i = 0;
    if (src) { for (; src[i] && i + 1 < cap; i++) dst[i] = src[i]; }
    dst[i] = 0;
}

// ---------------------------------------------------------------------------
// Diagnostic log. BOOT-SAFE: one CreateFileA/WriteFile/CloseHandle, no loop,
// no retry, no CRT stream, local HDD only. Each call writes one complete line
// and closes the handle, so a hang after this line shows the last step reached.
// Never pass credentials to this function.
// ---------------------------------------------------------------------------
static void LogLine(const char *fmt, ...)
{
    char msg[192];
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf(msg, sizeof(msg) - 1, fmt, ap);
    va_end(ap);
    msg[sizeof(msg) - 1] = 0;

    char line[224];
    int n = _snprintf(line, sizeof(line) - 3, "[%lu] %s", (unsigned long)GetTickCount(), msg);
    if (n < 0) n = (int)sizeof(line) - 3;
    if (n > (int)sizeof(line) - 3) n = (int)sizeof(line) - 3;
    line[n++] = '\r';
    line[n++] = '\n';
    line[n] = 0;

    HANDLE h = CreateFileA(CX_LOG_PATH, GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD sz = GetFileSize(h, NULL);
    if (sz == INVALID_FILE_SIZE || sz > CX_LOG_MAX) {
        SetFilePointer(h, 0, NULL, FILE_BEGIN);
        SetEndOfFile(h);
    } else {
        SetFilePointer(h, 0, NULL, FILE_END);
    }
    DWORD wrote = 0;
    WriteFile(h, line, (DWORD)n, &wrote, NULL);
    CloseHandle(h);
}

static void SetStatus(uint32_t st, uint32_t res, const wchar_t *msg)
{
    if (!g_chan) return;
    g_chan->state = st;
    g_chan->lastResult = res;
    g_chan->lastDetail = 0;
    if (msg) { _snwprintf((wchar_t *)g_chan->status, 159, L"%s", msg); g_chan->status[159] = 0; }
}

// ---------------------------------------------------------------------------
// Own configuration file (read as a plain text file, simple "Key=Value" lines)
// ---------------------------------------------------------------------------
static bool ReadTextFile(const char *path, char *buf, DWORD cap)
{
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD got = 0;
    BOOL ok = ReadFile(h, buf, cap - 1, &got, NULL);
    CloseHandle(h);
    if (!ok) return false;
    buf[got] = 0;
    return true;
}

// "Hdd1:\x" -> "\Device\Harddisk0\Partition1\x", "Usb0:\x" -> "\Device\Mass0\x", etc.
// A relative name is taken relative to the folder of the INI file.
static void ResolvePath(const char *baseDir, const char *in, char *out, size_t outCap)
{
    static const struct { const char *prefix; const char *device; } map[] = {
        { "hdd1:", "\\Device\\Harddisk0\\Partition1" },
        { "usb0:", "\\Device\\Mass0" },
        { "usb1:", "\\Device\\Mass1" },
        { "usb2:", "\\Device\\Mass2" },
        { "usb3:", "\\Device\\Mass3" },
    };
    if (in[0] && in[1] == ':') {
        for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++) {
            if (_strnicmp(in, map[i].prefix, 5) == 0) {
                _snprintf(out, outCap - 1, "%s%s", map[i].device, in + 5);
                out[outCap - 1] = 0;
                return;
            }
        }
        CopyText(out, outCap, in);
        return;
    }
    if (in[0] == '\\') { CopyText(out, outCap, in); return; }
    _snprintf(out, outCap - 1, "%s\\%s", baseDir, in);
    out[outCap - 1] = 0;
}

static void ParseIni(const char *text, const char *iniPath)
{
    char baseDir[260];
    CopyText(baseDir, sizeof baseDir, iniPath);
    char *last = strrchr(baseDir, '\\');
    if (last) *last = 0; else CopyText(baseDir, sizeof baseDir, "\\Device\\Harddisk0\\Partition1");

    const char *p = text;
    while (*p) {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        if (len >= 510) len = 510;
        char line[512];
        memcpy(line, p, len);
        line[len] = 0;
        while (len && (line[len - 1] == '\r' || line[len - 1] == ' ' || line[len - 1] == '\t')) line[--len] = 0;
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;
        if (*s && *s != ';' && *s != '#' && *s != '[') {
            char *eq = strchr(s, '=');
            if (eq) {
                *eq = 0;
                char *key = s;
                char *val = eq + 1;
                size_t kl = strlen(key);
                while (kl && (key[kl - 1] == ' ' || key[kl - 1] == '\t')) key[--kl] = 0;
                while (*val == ' ' || *val == '\t') val++;
                size_t vl = strlen(val);
                while (vl && (val[vl - 1] == ' ' || val[vl - 1] == '\t')) val[--vl] = 0;
                if (vl >= 2 && val[0] == '"' && val[vl - 1] == '"') { val[vl - 1] = 0; val++; }
                if (_stricmp(key, "Module") == 0 && val[0]) ResolvePath(baseDir, val, g_modulePath, sizeof g_modulePath);
            }
        }
        if (!eol) break;
        p = eol + 1;
    }
}

static void ReadIni(void)
{
    static const char *cands[] = {
        "\\Device\\Harddisk0\\Partition1\\OmniConnectXHost.ini",
        "\\Device\\Harddisk0\\Partition1\\Omni\\OmniConnectXHost.ini",
        "Hdd1:\\OmniConnectXHost.ini",
        "Hdd1:\\Omni\\OmniConnectXHost.ini",
        "\\Device\\Mass0\\OmniConnectXHost.ini",
        "Usb0:\\OmniConnectXHost.ini",
        "\\Device\\Mass0\\Omni\\OmniConnectXHost.ini",
        "Usb0:\\Omni\\OmniConnectXHost.ini",
        "\\Device\\Mass1\\OmniConnectXHost.ini",
        "Usb1:\\OmniConnectXHost.ini",
    };
    static char text[4096];
    for (size_t i = 0; i < sizeof(cands) / sizeof(cands[0]); i++) {
        if (ReadTextFile(cands[i], text, sizeof text)) {
            g_iniFound = true;
            CopyText(g_iniPath, sizeof g_iniPath, cands[i]);
            ParseIni(text, cands[i]);
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// Module and config. Only called from the worker thread, never from DllMain.
// ---------------------------------------------------------------------------
static bool LoadConnectX(void)
{
    if (g_hModule && g_pSmbStartup) return true;
    if (!g_hModule) {
        HANDLE h = NULL;
        NTSTATUS st = XexLoadImage(g_modulePath, 8, 0, &h);
        g_moduleError = (uint32_t)st;
        if (st < 0 || !h) { g_hModule = NULL; return false; }
        g_hModule = h;
    }
    PVOID fn = NULL;
    NTSTATUS st = XexGetProcedureAddress(g_hModule, (ULONG_PTR)CX_ORD_STARTUP, &fn);
    if (st < 0 || !fn) { g_moduleError = (uint32_t)st; return false; }
    g_pSmbStartup = (PFN_SmbStartup)fn;
    return true;
}

static bool WriteSmbConfig(const char *cfg)
{
    if (!g_haveSaved) {
        ZeroMemory(g_savedConfig, sizeof g_savedConfig);
        NTSTATUS gs = ExGetXConfigSetting(CX_CONFIG_CATEGORY, CX_CONFIG_SETTING, g_savedConfig,
                                          CX_CONFIG_SIZE, NULL);
        if (gs < 0) { g_moduleError = (uint32_t)gs; return false; }
        g_haveSaved = true;
    }
    NTSTATUS ss = ExSetXConfigSetting(CX_CONFIG_CATEGORY, CX_CONFIG_SETTING, (PVOID)cfg, CX_CONFIG_SIZE);
    if (ss != 0) { g_moduleError = (uint32_t)ss; return false; }
    g_configWritten = true;
    return true;
}

static bool RestoreSmbConfig(void)
{
    if (!g_configWritten) return true;
    if (!g_haveSaved) return false;
    NTSTATUS ss = ExSetXConfigSetting(CX_CONFIG_CATEGORY, CX_CONFIG_SETTING, g_savedConfig, CX_CONFIG_SIZE);
    if (ss != 0) { g_moduleError = (uint32_t)ss; return false; }
    g_configWritten = false;
    WipeBuffer(g_savedConfig, sizeof g_savedConfig);
    g_haveSaved = false;
    return true;
}

// ---------------------------------------------------------------------------
// Drive link and readiness check
// ---------------------------------------------------------------------------
static DWORD ProbePath(LPCSTR path)
{
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(path, &fd);
    if (h != INVALID_HANDLE_VALUE) { FindClose(h); return 0; }
    return GetLastError();
}

static DWORD ProbeWithRetry(LPCSTR path)
{
    DWORD err = 0;
    for (int i = 0; i < 3; i++) {
        err = ProbePath(path);
        if (err == 0) return 0;
        Sleep(300);
    }
    return err;
}

// Create \??\ConnX: -> \Network\Smb. Returns true when ConnX: is usable after the call.
// If the link already exists but does NOT open, a foreign mount is assumed and left alone.
static bool EnsureLink(bool *linkCreatedByUs, uint32_t *detail)
{
    if (g_linkCreated) { *linkCreatedByUs = true; return true; }
    CX_STRING link, dev;
    RtlInitAnsiString(&link, CX_LINK_NAME);
    RtlInitAnsiString(&dev, CX_DEVICE_NAME);
    NTSTATUS st = ObCreateSymbolicLink(&link, &dev);
    if (st >= 0) { g_linkCreated = true; *linkCreatedByUs = true; return true; }
    *detail = (uint32_t)st;
    // Something already named ConnX:. Use it only if it opens; never delete it.
    if (ProbeWithRetry(CX_PROBE_ROOT) == 0) { *linkCreatedByUs = false; return true; }
    return false;
}

static void DeleteOwnLink(void)
{
    if (!g_linkCreated) return;
    CX_STRING link;
    RtlInitAnsiString(&link, CX_LINK_NAME);
    ObDeleteSymbolicLink(&link);
    g_linkCreated = false;
}

// ---------------------------------------------------------------------------
// Failure classification (Win32 errors from the redirector and raw NTSTATUS)
// ---------------------------------------------------------------------------
static uint32_t MapError(DWORD err, const wchar_t **msg)
{
    switch (err) {
    case 86u: case 0xC000006Au:                       // ERROR_INVALID_PASSWORD, STATUS_WRONG_PASSWORD
        *msg = L"Wrong password"; return OCX_ERR_AUTH;
    case 1326u: case 0xC000006Du:                     // ERROR_LOGON_FAILURE, STATUS_LOGON_FAILURE
        *msg = L"Wrong username or password"; return OCX_ERR_AUTH;
    case 1317u: case 0xC0000064u:                     // ERROR_NO_SUCH_USER, STATUS_NO_SUCH_USER
        *msg = L"That username does not exist on the PC"; return OCX_ERR_AUTH;
    case 2202u:                                       // ERROR_BAD_USERNAME
        *msg = L"That username is not valid"; return OCX_ERR_AUTH;
    case 1385u: case 0xC0000061u:                     // ERROR_LOGON_TYPE_NOT_GRANTED
        *msg = L"Access denied. That Windows account is not allowed to log on to this PC"; return OCX_ERR_ACCESS;
    case 5u: case 0xC0000022u:                        // ERROR_ACCESS_DENIED, STATUS_ACCESS_DENIED
        *msg = L"Access denied. That Windows account cannot read this share"; return OCX_ERR_ACCESS;
    case 67u: case 0xC00000CCu:                       // ERROR_BAD_NET_NAME, STATUS_BAD_NETWORK_NAME
        *msg = L"Share not found on the PC. Check the share name"; return OCX_ERR_NOT_FOUND;
    case 53u: case 0xC00000BEu:                       // ERROR_BAD_NETPATH, STATUS_BAD_NETWORK_PATH
        *msg = L"PC not found. Check the computer name"; return OCX_ERR_NOT_FOUND;
    case 1231u: case 1232u: case 1203u: case 1234u:   // network/host unreachable, no route
    case 121u: case 64u: case 59u: case 0xC000023Cu: case 0xC000023Du: case 0xC00000C0u:
        *msg = L"The PC cannot be reached on the network"; return OCX_ERR_UNREACHABLE;
    case 2u: case 3u: case 0xC0000034u: case 0xC000003Au:
        *msg = L"Connected, but that folder was not found on the share"; return OCX_ERR_NOT_FOUND;
    default:
        *msg = NULL; return OCX_ERR_UNREACHABLE;
    }
}

static void RollbackOwn(void)
{
    DeleteOwnLink();
    RestoreSmbConfig();
    WipeBuffer(g_savedConfig, sizeof g_savedConfig);
    g_haveSaved = false;
}

// ---------------------------------------------------------------------------
// Operations
// ---------------------------------------------------------------------------
// Reads a UTF-16LE channel string into printable single-byte ANSI (the config is ANSI).
// Returns the length, or -1 when invalid / longer than maxAllowed.
static int ReadChanAnsi(const uint16_t *src, uint32_t len, uint32_t maxAllowed, char *out,
                        uint32_t outCap, bool upper, bool forbidSep)
{
    if (len > maxAllowed || len >= outCap) return -1;
    uint32_t i = 0;
    for (; i < len; i++) {
        uint16_t c = src[i];
        if (c == 0) break;
        if (c < 0x20 || c > 0x7E || c == '\t') return -1;
        if (forbidSep && (c == '\\' || c == '/')) return -1;
        if (upper && c >= 'a' && c <= 'z') c = (uint16_t)(c - 'a' + 'A');
        out[i] = (char)c;
    }
    out[i] = 0;
    return (int)i;
}

static void TrimSpaces(char *s)
{
    size_t n = strlen(s);
    while (n && s[n - 1] == ' ') s[--n] = 0;
    size_t lead = 0;
    while (s[lead] == ' ') lead++;
    if (lead) memmove(s, s + lead, strlen(s + lead) + 1);
}

static void DoConnect(void)
{
    char server[32], share[160], user[96], pass[32], cfg[CX_CONFIG_SIZE];
    ZeroMemory(server, sizeof server); ZeroMemory(share, sizeof share);
    ZeroMemory(user, sizeof user);     ZeroMemory(pass, sizeof pass);
    ZeroMemory(cfg, sizeof cfg);

    // 1. Validate inputs from the channel.
    int sl = ReadChanAnsi(g_chan->server, g_chan->serverLen, CX_MAX_SERVER, server, sizeof server, true, true);
    int hl = ReadChanAnsi(g_chan->share,  g_chan->shareLen,  CX_MAX_SHARE,  share,  sizeof share,  false, false);
    int ul = ReadChanAnsi(g_chan->user,   g_chan->userLen,   CX_MAX_USER,   user,   sizeof user,   false, false);
    int pl = ReadChanAnsi((const uint16_t *)g_chan->pass, g_chan->passLen, CX_MAX_PASS, pass, sizeof pass, false, false);
    if (sl <= 0 || hl <= 0 || ul < 0 || pl < 0) {
        WipeBuffer(pass, sizeof pass);
        SetStatus(OCX_FAILED, OCX_ERR_BAD_REQUEST,
                  L"Invalid settings: computer name (max 15), share (max 127) and username (max 63) are required; password max 14; plain ASCII only, no backslash in the computer name");
        return;
    }
    TrimSpaces(server); TrimSpaces(share); TrimSpaces(user);
    if (!server[0] || !share[0]) {
        WipeBuffer(pass, sizeof pass);
        SetStatus(OCX_FAILED, OCX_ERR_BAD_REQUEST, L"Computer name and share name are required");
        return;
    }

    // 2. Load module and resolve SmbStartup (ordinal 23).
    if (!LoadConnectX()) {
        WipeBuffer(pass, sizeof pass);
        SetStatus(OCX_FAILED, OCX_ERR_NO_MODULE,
                  L"connectx.xex was not found or could not be loaded. Check Module= in OmniConnectXHost.ini");
        g_chan->lastDetail = g_moduleError;
        return;
    }

    // 3. Build the module config: "<Computer>\<Share>\t<User>\t<Pass>\t" (ANSI, TABs).
    int total = _snprintf(cfg, CX_CONFIG_SIZE, "%s\\%s\t%s\t%s\t", server, share, user, pass);
    WipeBuffer(pass, sizeof pass);
    if (total < 0 || total >= (int)CX_CONFIG_SIZE) {
        WipeBuffer(cfg, sizeof cfg);
        SetStatus(OCX_FAILED, OCX_ERR_BAD_REQUEST, L"The computer, share and username together are too long");
        return;
    }

    // 4. Save old config in RAM, then write the new config.
    if (!WriteSmbConfig(cfg)) {
        WipeBuffer(cfg, sizeof cfg);
        SetStatus(OCX_FAILED, OCX_ERR_CONFIG, L"Could not read or save the share settings");
        g_chan->lastDetail = g_moduleError;
        return;
    }
    WipeBuffer(cfg, sizeof cfg);

    // 5. Start the redirector (SmbStartup, ordinal 23).
    HRESULT hr = g_pSmbStartup();
    if (hr < 0) {
        RollbackOwn();
        SetStatus(OCX_FAILED, OCX_ERR_STARTUP, L"The network redirector did not start");
        g_chan->lastDetail = (uint32_t)hr;
        return;
    }

    // 6. Create \??\ConnX: -> \Network\Smb.
    bool ours = false;
    uint32_t linkDetail = 0;
    if (!EnsureLink(&ours, &linkDetail)) {
        RollbackOwn();
        SetStatus(OCX_FAILED, OCX_ERR_LINK, L"Could not create the ConnX: drive");
        g_chan->lastDetail = linkDetail;
        return;
    }

    // 7. Verify the mount: ConnX:\Xbox360\System must open; otherwise the share root.
    DWORD err = ProbeWithRetry(CX_PROBE_SYSTEM);
    if (err == 0) {
        SetStatus(OCX_MOUNTED, OCX_OK, ours ? L"Connected" : L"Connected (using the existing ConnX: mount)");
        return;
    }
    DWORD rootErr = ProbeWithRetry(CX_PROBE_ROOT);
    if (rootErr == 0 && (err == 2u || err == 3u || err == 0xC0000034u || err == 0xC000003Au)) {
        SetStatus(OCX_MOUNTED, OCX_OK, L"Connected. The share has no Xbox360\\System folder");
        return;
    }

    // 8. Failure: remove what we made and put the old config back.
    DWORD code = rootErr ? rootErr : err;
    RollbackOwn();
    const wchar_t *msg = NULL;
    uint32_t res = MapError(code, &msg);
    wchar_t text[160];
    if (msg) _snwprintf(text, 159, L"%s", msg);
    else     _snwprintf(text, 159, L"Cannot open the shared folder (code %u)", (unsigned)code);
    text[159] = 0;
    SetStatus(OCX_FAILED, res, text);
    g_chan->lastDetail = code;
}

static void DoDisconnect(void)
{
    DeleteOwnLink();
    if (g_configWritten) {
        if (RestoreSmbConfig()) {
            SetStatus(OCX_IDLE, OCX_OK, L"Disconnected. Previous share settings restored");
        } else {
            SetStatus(OCX_FAILED, OCX_ERR_CONFIG, L"Disconnected, but the previous share settings could not be restored");
            g_chan->lastDetail = g_moduleError;
        }
        return;
    }
    WipeBuffer(g_savedConfig, sizeof g_savedConfig);
    g_haveSaved = false;
    SetStatus(OCX_IDLE, OCX_OK, L"Not connected");
}

// ---------------------------------------------------------------------------
// Worker thread. Started ONLY from OmniCxGetChannel (when Omni calls export 1),
// never from DllMain, so nothing here can run during the console boot.
// ---------------------------------------------------------------------------
static DWORD WINAPI HostThread(LPVOID)
{
    g_chan = &g_channel;
    LogLine("worker thread started (started by Omni channel call)");
    SetStatus(OCX_STARTING, OCX_OK, L"Starting: loading the ConnectX module");

    ReadIni();
    if (g_iniFound) LogLine("INI found: %s", g_iniPath);
    else            LogLine("INI not found; using default module path");
    LogLine("module path: %s", g_modulePath);
    ZeroMemory(g_savedConfig, sizeof g_savedConfig);

    if (LoadConnectX()) {
        LogLine("module load ok; SmbStartup ordinal 23 resolved");
        SetStatus(OCX_IDLE, OCX_OK, L"Ready. ConnectX module loaded");
    } else {
        LogLine("module load FAILED ntstatus=0x%08X", (unsigned)g_moduleError);
        wchar_t text[160];
        _snwprintf(text, 159, L"connectx.xex was not found or could not be loaded (module error 0x%08X). Check Module= in OmniConnectXHost.ini",
                   (unsigned)g_moduleError);
        text[159] = 0;
        SetStatus(OCX_FAILED, OCX_ERR_NO_MODULE, text);
        g_chan->lastDetail = g_moduleError;
    }

    uint32_t seen = g_chan->reqSeq;
    for (;;) {
        Sleep(100);
        uint32_t seq = g_chan->reqSeq;
        if (seq == seen) continue;
        seen = seq;
        uint32_t op = g_chan->reqOp;
        LogLine("request op=%u start", (unsigned)op);
        switch (op) {
        case OCX_OP_CONNECT:    DoConnect(); break;
        case OCX_OP_DISCONNECT: DoDisconnect(); break;
        case OCX_OP_RESTORE:    DoDisconnect(); break;
        case OCX_OP_STATUS:
        default: break;   // just acknowledge; state/lastResult/status stay as they are
        }
        WipeBuffer(g_chan->pass, sizeof(g_chan->pass));
        g_chan->passLen = 0;
        InterlockedExchange((volatile LONG *)&g_chan->rspSeq, (LONG)seen);
        LogLine("request op=%u done state=%u res=0x%08X detail=0x%08X",
                (unsigned)op, (unsigned)g_chan->state,
                (unsigned)g_chan->lastResult, (unsigned)g_chan->lastDetail);
    }
}

// Export ordinal 1 (see OmniConnectXHost.def). Omni360 gets the module handle with
// XexGetModuleHandle("OmniConnectXHost.xex", &h) and this function with
// XexGetProcedureAddress(h, 1, &fn), then uses the returned page as its channel.
// The page lives in this system module's memory; no file, no named section.
// The first call starts the worker thread (this is the "after Omni calls the channel"
// trigger; the worker is never started at boot).
extern "C" OmniCxChannel *OmniCxGetChannel(void)
{
    if (InterlockedExchange(&g_threadStarted, 1) == 0) {
        LogLine("Omni called OmniCxGetChannel; starting worker thread");
        DWORD tid = 0;
        HANDLE h = CreateThread(NULL, 0, HostThread, NULL, 0, &tid);
        if (h) CloseHandle(h);
        else {
            LogLine("worker thread create FAILED");
            SetStatus(OCX_FAILED, OCX_ERR_STARTUP, L"The host could not start its worker thread");
        }
    }
    return &g_channel;
}

// XEX entry point (DLL-style XEX, called by the CRT with DLL_PROCESS_ATTACH).
// BOOT-SAFETY RULE: this runs inside DashLaunch's boot-time plugin load. It must do a
// minimal init and return immediately. No thread, no INI read, no XexLoadImage, no
// SmbStartup, no config, no link, no loop, no wait. The single LogLine is the bounded
// diagnostic line that proves the entry was reached (one file open/write/close on the
// local HDD, no retry, no network).
BOOL WINAPI DllMain(HANDLE, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        ZeroMemory(&g_channel, sizeof(g_channel));
        g_chan = &g_channel;
        g_channel.version = OMNI_CX_CHANNEL_VERSION;
        SetStatus(OCX_IDLE, OCX_OK, L"Host loaded. Waiting for Omni");
        LogLine("entry reached (DLL_PROCESS_ATTACH); boot path does init and log only; no thread, no INI, no module load");
    }
    return TRUE;
}
