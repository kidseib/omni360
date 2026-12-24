// SPDX-License-Identifier: AGPL-3.0-only
#include "../connectx/ConnectXConfig.h"
#include "../connectx/ConnectXMount.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
using namespace OmniPlugins;

int main()
{
    // Server: the owner's PC name or a private IPv4.
    assert(ConnectXServerValid("ErrorPC"));
    assert(ConnectXServerValid("192.168.1.50"));
    assert(ConnectXServerValid("10.0.0.5"));
    assert(!ConnectXServerValid("8.8.8.8"));
    assert(!ConnectXServerValid("http://ErrorPC"));
    assert(!ConnectXServerValid("Error PC"));
    assert(!ConnectXServerValid("999.999.999.999"));
    assert(!ConnectXServerValid("-bad"));
    assert(!ConnectXServerValid("bad-"));
    assert(!ConnectXServerValid(""));
    assert(!ConnectXServerValid("a.very.long.host.name.that.is.too.long.for.a.single.share.field.anyway"));

    assert(ConnectXShareValid("XboxGames"));
    assert(ConnectXShareValid("Games Share"));
    assert(!ConnectXShareValid("\\\\ErrorPC\\XboxGames"));
    assert(!ConnectXShareValid("a/b"));
    assert(!ConnectXShareValid(".."));
    assert(!ConnectXShareValid(""));

    assert(ConnectXUserValid("xbox"));
    assert(!ConnectXUserValid("two words"));
    assert(!ConnectXUserValid(""));
    assert(ConnectXPasswordValid("xbox"));
    assert(ConnectXPasswordValid(""));
    assert(!ConnectXPasswordValid("line\nbreak"));

    ConnectXConfig config;
    strcpy(config.server, "ErrorPC");
    strcpy(config.share, "XboxGames");
    strcpy(config.user, "xbox");
    strcpy(config.folder, "ConX:\\Games");
    char reason[160];
    assert(ConnectXConfigValid(config, "xbox", reason, sizeof(reason)));
    char unc[140];
    ConnectXShareUnc(config, unc, sizeof(unc));
    assert(strcmp(unc, "\\\\ErrorPC\\XboxGames") == 0);

    strcpy(config.folder, "ConX:");
    assert(ConnectXConfigValid(config, "xbox", reason, sizeof(reason)));
    strcpy(config.folder, "ConX:\\..\\Games");
    assert(!ConnectXConfigValid(config, "xbox", reason, sizeof(reason)));
    assert(strstr(reason, "ConX:") != 0);
    strcpy(config.folder, "ConX:\\Games");

    // Native mount seam: cleanly unavailable, never claims success.
    assert(OMNI_CONNECTX_NATIVE_MOUNT_VERIFIED == 0);
    ConnectXMountReport report = ConnectXConnect(config, "xbox");
    assert(report.result == ConnectXMountUnavailable);
    assert(report.message[0] != '\0');
    assert(strstr(report.message, "not implemented") != 0);
    ConnectXConfig bad = config;
    bad.share[0] = '\0';
    report = ConnectXConnect(bad, "xbox");
    assert(report.result == ConnectXMountInvalidConfig);
    report = ConnectXDisconnect(config);
    assert(report.result == ConnectXMountUnavailable);
    assert(report.message[0] != '\0');
    puts("ConnectX configuration and mount seam tests passed");
    return 0;
}
