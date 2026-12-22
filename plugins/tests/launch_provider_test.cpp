// SPDX-License-Identifier: AGPL-3.0-only
#include "../PluginRegistry.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using namespace OmniPlugins;

static bool configPresent = true;
static bool executablePresent = true;
static int fileChecks = 0;

static bool TestFile(const char *path)
{
    ++fileChecks;
    const char *name = strrchr(path, '\\');
    if (!name)
        return false;
    if (strcmp(name + 1, "netiso.cfg") == 0)
        return configPresent;
    if (strcmp(name + 1, "default.xex") == 0)
        return executablePresent;
    return false;
}

static LaunchPlan Test(const char *path)
{
    Request request = { path };
    Services services = { TestFile };
    PluginState state;
    SetEnabled(state, PluginNetIso, "yes");
    return ResolveBuiltInLaunch(request, services, state);
}

static Decision UnknownDecision(const Request &, const Services &)
{
    return Decide(99, "unsupported decision");
}

int main()
{
    assert(Test("Hdd1:\\Games\\Example").action == NotHandled);
    assert(Test("Usb0:\\Games\\Example").action == NotHandled);
    assert(Test("Hdd1:\\NetISO-backup\\Example").action == NotHandled);
    assert(fileChecks == 0);
    LaunchPlan plan = Test("Hdd1:\\NetISO\\Example");
    assert(plan.action == LaunchDefaultXex);
    assert(strcmp(plan.executable, "Hdd1:\\NetISO\\Example\\default.xex") == 0);
    assert(strcmp(plan.provider, "netiso") == 0);
    assert(Test("hdd1:\\netiso\\Example").action == LaunchDefaultXex);

    configPresent = false;
    assert(Test("Hdd1:\\NetISO\\Example").action == BlockLaunch);
    configPresent = true;
    executablePresent = false;
    assert(Test("Hdd1:\\NetISO\\Example").action == BlockLaunch);
    executablePresent = true;

    const int before = fileChecks;
    assert(Test("Hdd1:\\NetISO\\").action == BlockLaunch);
    assert(Test("Hdd1:\\NetISO").action == BlockLaunch);
    assert(Test("Hdd1:\\NetISO\\..").action == BlockLaunch);
    assert(Test("Hdd1:\\NetISO\\A\\B").action == BlockLaunch);
    assert(Test("Hdd1:\\NetISO\\A/B").action == BlockLaunch);
    assert(Test("Hdd1:\\NetISO\\A:*").action == BlockLaunch);
    assert(Test("Hdd1:\\NetISO\\A.").action == BlockLaunch);
    assert(Test("Hdd1:\\NetISO\\A ").action == BlockLaunch);
    assert(fileChecks == before);

    char longPath[700];
    strcpy(longPath, "Hdd1:\\NetISO\\");
    memset(longPath + strlen(longPath), 'a', 650);
    longPath[sizeof("Hdd1:\\NetISO\\") - 1 + 650] = '\0';
    assert(Test(longPath).action == BlockLaunch);

    Request request = { "Hdd1:\\NetISO\\Example" };
    Services services = { TestFile };
    LaunchProvider p[2] = { NetIsoProvider(), NetIsoProvider() };
    assert(ResolveLaunch(request, services, p, 2).action == BlockLaunch);
    p[0].version++;
    assert(ResolveLaunch(request, services, p, 1).action == NotHandled);
    p[0] = NetIsoProvider();
    p[0].size--;
    assert(ResolveLaunch(request, services, p, 1).action == NotHandled);
    p[0] = NetIsoProvider();
    p[0].prepare = UnknownDecision;
    assert(ResolveLaunch(request, services, p, 1).action == BlockLaunch);
    assert(ResolveLaunch(request, services, 0, 0).action == NotHandled);
    Services noFiles = { 0 };
    p[0] = NetIsoProvider();
    assert(ResolveLaunch(request, noFiles, p, 1).action == BlockLaunch);
    char output[10];
    assert(!ChildFile("Hdd1:\\NetISO\\Example", "default.xex", output, sizeof(output)));
    assert(output[0] == '\0');
    assert(!ChildFile("Hdd1:\\NetISO\\Example", "..\\default.xex", output, sizeof(output)));
    assert(!IsLocalFolder("Hdd1:\\Games\\..\\Example"));
    assert(!IsLocalFolder("Dvd:\\Example"));
    puts("Launch provider tests passed");
    return 0;
}
