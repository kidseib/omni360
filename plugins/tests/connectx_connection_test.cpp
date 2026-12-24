// SPDX-License-Identifier: AGPL-3.0-only
#pragma warning(disable: 4127) // asserts are constant in this test
#include "../connectx/ConnectXConnection.h"
#include <stdio.h>
#include <string.h>
using namespace OmniPlugins;
#undef assert
#define assert(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main()
{
    char out[160];
    // Server: private IPv4 or 1-15 character NetBIOS name.
    assert(ValidConnectXServer("192.168.1.50"));
    assert(ValidConnectXServer("10.0.0.5"));
    assert(ValidConnectXServer("172.16.4.9"));
    assert(ValidConnectXServer("DESKTOP-ABC"));
    assert(ValidConnectXServer("PC1"));
    assert(!ValidConnectXServer(""));
    assert(!ValidConnectXServer("8.8.8.8"));
    assert(!ValidConnectXServer("192.168.1"));
    assert(!ValidConnectXServer("192.168.1.256"));
    assert(!ValidConnectXServer("DESKTOP PC"));
    assert(ValidConnectXServer("A-TOO-LONG-NAME"));
    assert(!ValidConnectXServer("A-TOO-LONG-NAME1"));
    assert(!ValidConnectXServer("-PC"));
    assert(!ValidConnectXServer("PC-"));
    assert(!ValidConnectXServer("PC\\share"));
    assert(!ValidConnectXServer("PC:445"));

    // Share: no separators, no trailing dot/space.
    assert(ValidConnectXShare("XboxGames"));
    assert(ValidConnectXShare("My Share"));
    assert(ValidConnectXShare("xbox-games_1.2"));
    assert(ValidConnectXShare("Games$"));
    assert(!ValidConnectXShare(""));
    assert(!ValidConnectXShare("Games\\Sub"));
    assert(!ValidConnectXShare("Games/Sub"));
    assert(!ValidConnectXShare("Games."));
    assert(!ValidConnectXShare("Games "));
    assert(!ValidConnectXShare("Games:1"));
    char longShare[120];
    memset(longShare, 'a', sizeof(longShare));
    longShare[81] = '\0';
    assert(!ValidConnectXShare(longShare));
    longShare[80] = '\0';
    assert(ValidConnectXShare(longShare));

    // Username and password are optional, printable and bounded.
    assert(ValidConnectXUsername(""));
    assert(ValidConnectXUsername("PC\\josh"));
    assert(ValidConnectXUsername("josh@example.com"));
    assert(!ValidConnectXUsername("bad\nname"));
    assert(ValidConnectXPassword(""));
    assert(ValidConnectXPassword("p@ss word 1"));
    assert(!ValidConnectXPassword("bad\tpass"));
    char longPass[140];
    memset(longPass, 'x', sizeof(longPass));
    longPass[128] = '\0';
    assert(!ValidConnectXPassword(longPass));
    longPass[127] = '\0';
    assert(ValidConnectXPassword(longPass));

    // Validation order and messages.
    assert(ValidateConnectXConnection("", "share", "", "") == CXErrorServerRequired);
    assert(ValidateConnectXConnection("8.8.8.8", "share", "", "") == CXErrorServerInvalid);
    assert(ValidateConnectXConnection("192.168.1.5", "", "", "") == CXErrorShareRequired);
    assert(ValidateConnectXConnection("192.168.1.5", "bad/share", "", "") == CXErrorShareInvalid);
    assert(ValidateConnectXConnection("192.168.1.5", "share", "bad\nuser", "") == CXErrorUsernameInvalid);
    assert(ValidateConnectXConnection("192.168.1.5", "share", "user", "bad\tpass") == CXErrorPasswordInvalid);
    assert(ValidateConnectXConnection("192.168.1.5", "share", "user", "pass") == CXErrorNone);
    assert(strcmp(ConnectXErrorText(CXErrorMountUnavailable), "") != 0);
    assert(strstr(ConnectXErrorText(CXErrorMountUnavailable), "host callback") != NULL);
    assert(strstr(ConnectXErrorText(CXErrorMountUnavailable), "No share was mounted") != NULL);

    // Names are normalised; hostnames become upper case, IPv4 unchanged.
    assert(NormalizeConnectXServer("  desktop-pc ", out, sizeof(out)));
    assert(strcmp(out, "DESKTOP-PC") == 0);
    assert(NormalizeConnectXServer("192.168.1.9", out, sizeof(out)));
    assert(strcmp(out, "192.168.1.9") == 0);
    assert(!NormalizeConnectXServer("two words", out, 3));

    // UNC remote name for the native layer.
    assert(ConnectXRemoteName("DESKTOP-PC", "XboxGames", out, sizeof(out)));
    assert(strcmp(out, "\\\\DESKTOP-PC\\XboxGames") == 0);
    assert(!ConnectXRemoteName("8.8.8.8", "XboxGames", out, sizeof(out)));
    assert(!ConnectXRemoteName("192.168.1.5", "bad/share", out, sizeof(out)));
    assert(!ConnectXRemoteName("192.168.1.5", "XboxGames", out, 5));

    // Masking never shows the password.
    ConnectXPasswordLabel("secret123", out, sizeof(out));
    assert(strcmp(out, "********") == 0);
    assert(strstr(out, "secret") == NULL);
    ConnectXPasswordLabel("", out, sizeof(out));
    assert(strcmp(out, "Not set") == 0);
    ConnectXPasswordLabel("abc", out, 3);
    assert(strcmp(out, "**") == 0);

    // State machine: connect, success, failure, disconnect and stale tickets.
    ConnectXConnection c;
    assert(c.state == ConnectXDisconnected);
    assert(strcmp(ConnectXStateText(c.state), "Disconnected") == 0);
    unsigned long first = c.Begin();
    assert(c.state == ConnectXConnecting);
    assert(strcmp(ConnectXStateText(c.state), "Connecting") == 0);
    unsigned long second = c.Begin();
    assert(first != second);
    // The old worker's result is stale and must not change state.
    assert(!c.Complete(first));
    assert(c.state == ConnectXConnecting);
    assert(c.Fail(second, CXErrorServerUnreachable));
    assert(c.state == ConnectXStateError);
    assert(c.error == CXErrorServerUnreachable);
    assert(strcmp(ConnectXStateText(c.state), "Error") == 0);
    // Disconnect clears the error and reduces later results to stale.
    c.Disconnect();
    assert(c.state == ConnectXDisconnected && c.error == CXErrorNone);
    assert(!c.Complete(second));
    unsigned long third = c.Begin();
    // Disconnect while connecting cancels the in-flight result.
    c.Disconnect();
    assert(!c.Complete(third));
    assert(c.state == ConnectXDisconnected);
    unsigned long fourth = c.Begin();
    assert(c.Complete(fourth));
    assert(c.state == ConnectXConnected && c.error == CXErrorNone);
    assert(strcmp(ConnectXStateText(c.state), "Connected") == 0);
    unsigned long fifth = c.Begin();
    assert(c.state == ConnectXConnecting);
    assert(!c.Complete(fourth)); // old success ignored
    assert(c.Fail(fifth, CXErrorMountUnavailable));
    assert(c.state == ConnectXStateError && c.error == CXErrorMountUnavailable);

    puts("ConnectX connection settings and state tests passed");
    return 0;
}
