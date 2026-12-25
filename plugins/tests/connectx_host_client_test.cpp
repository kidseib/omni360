// SPDX-License-Identifier: AGPL-3.0-only
// Host-side tests for the OmniConnectXHost.xex client contract: field
// validation, UTF-16LE channel request building, timeout/busy waiting with a
// fake clock and fake host, result/status mapping, and absent-host message.
#include "../connectx/ConnectXHostClient.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using namespace OmniPlugins;

static void SetStatus(OmniCxChannel *ch, const char *ascii)
{
    memset((void *)ch->status, 0, sizeof(ch->status));
    for (size_t i = 0; ascii && ascii[i] && i + 1 < 160; ++i)
        ((uint16_t *)ch->status)[i] = (uint16_t)(unsigned char)ascii[i];
}

static void ResetChannel(OmniCxChannel *ch)
{
    memset(ch, 0, sizeof(*ch));
    ch->version = OMNI_CX_CHANNEL_VERSION;
    ch->state = OCX_IDLE;
    ch->lastResult = OCX_OK;
}

// Fake clock/host. The host action runs at a chosen elapsed time.
struct FakeHost
{
    uint32_t now;
    OmniCxChannel *ch;
    uint32_t seq;
    bool respond;
    uint32_t respondAt;
    uint32_t respondState;
    uint32_t respondResult;
    const char *respondStatus;
    bool makeBusy;
    uint32_t busyAt;
    int sleeps;
};

static uint32_t FakeNow(void *ctx)
{
    return ((FakeHost *)ctx)->now;
}

static void FakeSleep(void *ctx, uint32_t ms)
{
    FakeHost *host = (FakeHost *)ctx;
    host->sleeps++;
    host->now += ms;
    if (host->makeBusy && host->now >= host->busyAt)
    {
        host->ch->reqSeq = host->seq + 1;
        return;
    }
    if (host->respond && host->now >= host->respondAt && host->ch->rspSeq != host->seq)
    {
        host->ch->state = host->respondState;
        host->ch->lastResult = host->respondResult;
        SetStatus(host->ch, host->respondStatus);
        ConnectXHostClearSecrets(host->ch);
        host->ch->rspSeq = host->seq;
    }
}

static ConnectXHostClock FakeClock(FakeHost *host)
{
    ConnectXHostClock clock;
    clock.context = host;
    clock.nowMs = FakeNow;
    clock.sleepMs = FakeSleep;
    return clock;
}

int main()
{
    // 1. Field validation matches the host limits, including the Guest route.
    assert(ConnectXHostServerValid("ErrorPC"));
    assert(ConnectXHostServerValid("192.168.1.50"));
    assert(!ConnectXHostServerValid(""));
    assert(!ConnectXHostServerValid("DESKTOP-PC-TOO-LONG"));
    assert(!ConnectXHostServerValid("bad\\name"));
    assert(!ConnectXHostServerValid("bad/name"));
    assert(!ConnectXHostServerValid("bad name"));
    assert(!ConnectXHostServerValid("8.8.8.8"));
    assert(ConnectXHostShareValid("XboxGames"));
    assert(ConnectXHostShareValid("Games Share"));
    char longShare[140];
    memset(longShare, 'a', 127); longShare[127] = '\0';
    assert(ConnectXHostShareValid(longShare));
    longShare[127] = 'b'; longShare[128] = '\0';
    assert(!ConnectXHostShareValid(longShare));
    assert(!ConnectXHostShareValid("a/b"));
    assert(!ConnectXHostShareValid("bad\tname"));
    assert(ConnectXHostUserValid(""));
    assert(ConnectXHostUserValid("xbox"));
    assert(!ConnectXHostUserValid("bad\tname"));
    char longUser[70];
    memset(longUser, 'u', 64); longUser[64] = '\0';
    assert(!ConnectXHostUserValid(longUser));
    assert(ConnectXHostPasswordValid(""));
    assert(ConnectXHostPasswordValid("1234567890abcd")); // 14
    assert(!ConnectXHostPasswordValid("1234567890abcde")); // 15
    assert(!ConnectXHostPasswordValid("bad\tpass"));
    assert(ConnectXHostPasswordValid("pass word"));

    ConnectXConfig config;
    strcpy(config.server, "ErrorPC");
    strcpy(config.share, "XboxGames");
    strcpy(config.user, "xbox");
    strcpy(config.folder, "ConnX:\\Games");
    char reason[192];
    assert(ConnectXHostConfigValid(config, "secret", reason, sizeof(reason)));
    // Guest route: empty user and password is valid.
    config.user[0] = '\0';
    assert(ConnectXHostConfigValid(config, "", reason, sizeof(reason)));
    strcpy(config.user, "xbox");
    assert(!ConnectXHostConfigValid(config, "1234567890abcde", reason, sizeof(reason)));
    strstr(reason, "14");
    strcpy(config.folder, "Hdd1:\\Games");
    assert(!ConnectXHostConfigValid(config, "secret", reason, sizeof(reason)));
    strcpy(config.folder, "ConX:\\Games");
    assert(ConnectXHostConfigValid(config, "secret", reason, sizeof(reason)));

    // 2. Absent host and status line.
    ConnectXHostOutcome absent = ConnectXHostOutcomeFor(ConnectXHostAbsent);
    assert(!absent.success);
    assert(strstr(absent.message, "not running") != NULL);
    char line[300];
    ConnectXHostStatusLine(NULL, line, sizeof(line));
    assert(strstr(line, "Host not running") != NULL);
    assert(strstr(line, NetworkHostMissingMessage()) != NULL);

    // 3. Request message building: UTF-16LE fields, lengths, op, seq and wipe.
    OmniCxChannel ch;
    ResetChannel(&ch);
    assert(ConnectXHostChannelUsable(&ch) && ConnectXHostChannelIdle(&ch));
    SetStatus(&ch, "stale");
    ch.reqOp = 0;
    assert(ConnectXHostBuildRequest(&ch, OCX_OP_CONNECT, "ErrorPC", "XboxGames",
                                    "xbox", "pass1"));
    assert(ch.reqSeq == 1 && !ConnectXHostChannelIdle(&ch));
    assert(ch.reqOp == OCX_OP_CONNECT);
    assert(ch.status[0] == 0);
    assert(ch.serverLen == 7 && ch.shareLen == 9 && ch.userLen == 4 && ch.passLen == 5);
    assert(ch.server[0] == 'E' && ch.server[6] == 'C' && ch.server[7] == 0);
    assert(ch.share[0] == 'X' && ch.share[8] == 's' && ch.share[9] == 0);
    assert(ch.user[0] == 'x' && ch.user[3] == 'x' && ch.user[4] == 0);
    assert(ch.pass[0] == 'p' && ch.pass[1] == 0 && ch.pass[8] == '1' && ch.pass[9] == 0);
    assert(ch.pass[10] == 0);
    // Build refuses invalid fields and never advances reqSeq.
    assert(!ConnectXHostBuildRequest(&ch, OCX_OP_CONNECT, "Bad\\PC", "XboxGames", "u", ""));
    assert(ch.reqSeq == 1);
    // Host wipes its copy; client clears pass bytes and fields.
    ConnectXHostClearSecrets(&ch);
    assert(ch.passLen == 0 && ch.pass[0] == 0 && ch.pass[8] == 0);
    ConnectXHostClearFields(&ch);
    assert(ch.serverLen == 0 && ch.share[0] == 0 && ch.user[0] == 0);
    // Disconnect request carries no fields and advances reqSeq.
    ch.rspSeq = ch.reqSeq;
    assert(ConnectXHostBuildRequest(&ch, OCX_OP_DISCONNECT, "", "", "", ""));
    assert(ch.reqSeq == 2 && ch.reqOp == OCX_OP_DISCONNECT && ch.serverLen == 0);

    // 4. Timeout with a fake host that never answers.
    ResetChannel(&ch);
    assert(ConnectXHostBuildRequest(&ch, OCX_OP_CONNECT, "ErrorPC", "XboxGames", "xbox", "pw"));
    FakeHost host;
    memset(&host, 0, sizeof(host));
    host.ch = &ch;
    host.seq = ch.reqSeq;
    host.respond = false;
    ConnectXHostClock clock = FakeClock(&host);
    assert(ConnectXHostWaitResponse(&ch, host.seq, clock, ConnectXHostRequestTimeoutMs) ==
           ConnectXHostWaitTimedOut);
    assert(host.now >= ConnectXHostRequestTimeoutMs && host.sleeps > 0);
    ConnectXHostOutcome to = ConnectXHostOutcomeFor(ConnectXHostTimeout);
    assert(!to.success && strstr(to.message, "timeout") != NULL);

    // 5. Host busy: another request takes the sequence while waiting.
    ResetChannel(&ch);
    assert(ConnectXHostBuildRequest(&ch, OCX_OP_CONNECT, "ErrorPC", "XboxGames", "xbox", "pw"));
    memset(&host, 0, sizeof(host));
    host.ch = &ch;
    host.seq = ch.reqSeq;
    host.makeBusy = true;
    host.busyAt = 30;
    clock = FakeClock(&host);
    assert(ConnectXHostWaitResponse(&ch, host.seq, clock, ConnectXHostRequestTimeoutMs) ==
           ConnectXHostWaitBusy);
    ConnectXHostOutcome busy = ConnectXHostOutcomeFor(ConnectXHostBusy);
    assert(!busy.success && strstr(busy.message, "busy") != NULL);

    // 6. Fake host success, with status text; success requires mounted + OK.
    ResetChannel(&ch);
    assert(ConnectXHostBuildRequest(&ch, OCX_OP_CONNECT, "ErrorPC", "XboxGames", "xbox", "pw"));
    memset(&host, 0, sizeof(host));
    host.ch = &ch;
    host.seq = ch.reqSeq;
    host.respond = true;
    host.respondAt = 100;
    host.respondState = OCX_MOUNTED;
    host.respondResult = OCX_OK;
    host.respondStatus = "Connected. The share has no Xbox360\\System folder";
    clock = FakeClock(&host);
    assert(ConnectXHostWaitResponse(&ch, host.seq, clock, ConnectXHostRequestTimeoutMs) ==
           ConnectXHostWaitAnswered);
    ConnectXHostOutcome ok = ConnectXHostInterpretConnect(&ch, host.seq);
    assert(ok.success && ok.code == OCX_OK);
    assert(strstr(ok.message, "Connected") != NULL);
    ConnectXHostClearFields(&ch);

    // Status line from live channel.
    char status[160];
    assert(ConnectXHostReadStatus(&ch, status, sizeof(status)));
    assert(strcmp(status, "Connected. The share has no Xbox360\\System folder") == 0);

    // Mounted state with a non-OK result must never be success.
    ResetChannel(&ch);
    ch.reqSeq = ch.rspSeq = 5;
    ch.state = OCX_MOUNTED;
    ch.lastResult = OCX_ERR_AUTH;
    ConnectXHostOutcome bad = ConnectXHostInterpretConnect(&ch, 5);
    assert(!bad.success && bad.code == OCX_ERR_AUTH);
    // OK result but not mounted must not be success.
    ResetChannel(&ch);
    ch.reqSeq = ch.rspSeq = 6;
    ch.state = OCX_IDLE;
    ch.lastResult = OCX_OK;
    bad = ConnectXHostInterpretConnect(&ch, 6);
    assert(!bad.success && bad.code == ConnectXHostNotMounted);
    assert(strstr(bad.message, "No share was mounted") != NULL);
    // Stale response sequence is rejected.
    assert(!ConnectXHostInterpretConnect(&ch, 4).success);

    // 7. Every real host error maps to plain words.
    struct { uint32_t code; const char *words; } map[] = {
        { OCX_ERR_NO_MODULE, "module not found" },
        { OCX_ERR_STARTUP, "startup failed" },
        { OCX_ERR_CONFIG, "Config write failed" },
        { OCX_ERR_LINK, "Mount link failed" },
        { OCX_ERR_UNREACHABLE, "ConnX:\\Xbox360\\System did not open" },
        { OCX_ERR_OTHER_HOST, "Another ConnectX host" },
        { OCX_ERR_BAD_REQUEST, "Host rejected the settings" },
        { OCX_ERR_AUTH, "Wrong username or password" },
        { OCX_ERR_NOT_FOUND, "Share or PC not found" },
        { OCX_ERR_ACCESS, "Access denied" }
    };
    for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); ++i)
    {
        ResetChannel(&ch);
        ch.reqSeq = ch.rspSeq = 9;
        ch.state = OCX_FAILED;
        ch.lastResult = map[i].code;
        ConnectXHostOutcome out = ConnectXHostInterpretConnect(&ch, 9);
        assert(!out.success && out.code == map[i].code);
        assert(strstr(out.message, map[i].words) != NULL);
    }

    // 8. Disconnect: success only from idle + OK; restore failure is reported.
    ResetChannel(&ch);
    assert(ConnectXHostBuildRequest(&ch, OCX_OP_DISCONNECT, "", "", "", ""));
    memset(&host, 0, sizeof(host));
    host.ch = &ch;
    host.seq = ch.reqSeq;
    host.respond = true;
    host.respondAt = 100;
    host.respondState = OCX_IDLE;
    host.respondResult = OCX_OK;
    host.respondStatus = "Disconnected. Previous share settings restored";
    clock = FakeClock(&host);
    assert(ConnectXHostWaitResponse(&ch, host.seq, clock, ConnectXHostRequestTimeoutMs) ==
           ConnectXHostWaitAnswered);
    ConnectXHostOutcome disc = ConnectXHostInterpretDisconnect(&ch, host.seq);
    assert(disc.success && strstr(disc.message, "Disconnected") != NULL);
    ResetChannel(&ch);
    ch.reqSeq = ch.rspSeq = 12;
    ch.state = OCX_FAILED;
    ch.lastResult = OCX_ERR_CONFIG;
    disc = ConnectXHostInterpretDisconnect(&ch, 12);
    assert(!disc.success && strstr(disc.message, "Config write failed") != NULL);
    ResetChannel(&ch);
    ch.reqSeq = ch.rspSeq = 13;
    ch.state = OCX_MOUNTED;
    ch.lastResult = OCX_OK;
    disc = ConnectXHostInterpretDisconnect(&ch, 13);
    assert(!disc.success && disc.code == ConnectXHostNotDisconnected);

    // 9. Ready status line before first Connect.
    ResetChannel(&ch);
    SetStatus(&ch, "Ready. ConnectX module loaded");
    ConnectXHostStatusLine(&ch, line, sizeof(line));
    assert(strcmp(line, "Host: Ready. ConnectX module loaded") == 0);
    assert(!ConnectXHostChannelUsable(NULL));

    printf("connectx_host_client_test: PASS\n");
    return 0;
}
