// SPDX-License-Identifier: AGPL-3.0-only
// Tests the SDK v2 launch-provider contract and host resolution with a test
// provider registered by the test itself. The core builds no providers.
#include "../PluginRegistry.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using namespace OmniPlugins;

static bool configPresent = true;
static bool executablePresent = true;
static int fileChecks = 0;
static int probes = 0;
static bool reachable = true;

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

static bool TestReach(unsigned networkIdentity)
{
    ++probes;
    return networkIdentity == NetworkNetIso && reachable;
}

static bool ClaimsTest(const Request &request)
{
    const char *root = "Hdd1:\\NetISO\\";
    return StartsWithNoCase(request.folder, root);
}

static Decision PrepareTest(const Request &request, const Services &services)
{
    if (!ClaimsTest(request))
        return Decide(NotHandled, 0);
    if (!IsLocalFolder(request.folder))
        return Decide(BlockLaunch, "invalid test tile folder");
    char config[PathCapacity];
    if (!ChildFile(request.folder, "netiso.cfg", config, sizeof(config)) ||
        !services.isFile || !services.isFile(config))
        return Decide(BlockLaunch, "test tile is missing netiso.cfg");
    return Decide(LaunchDefaultXex, 0);
}

static LaunchProvider TestProvider()
{
    LaunchProvider p = { LaunchProviderVersion, sizeof(LaunchProvider), "netiso", PrepareTest, NetworkNetIso };
    return p;
}

static PluginDescriptor TestDescriptor()
{
    PluginDescriptor d;
    memset(&d, 0, sizeof(d));
    d.version = PluginSdkVersion;
    d.size = sizeof(PluginDescriptor);
    d.id = "netiso";
    d.name = "Test network plugin";
    d.description = "Test provider";
    d.settingKey = "plugin-netiso: ";
    d.enabledByDefault = false;
    d.claims = ClaimsTest;
    d.launchProvider = TestProvider;
    d.diagnostic = 0;
    d.networkIdentity = NetworkNetIso;
    d.networkName = "NetISO";
    return d;
}

static LaunchPlan Test(const char *path, PluginState &state)
{
    Request request = { path };
    Services services = { TestFile, 0 };
    return ResolveBuiltInLaunch(request, services, state);
}

int main()
{
    ClearPluginDescriptors();
    assert(RegisterPluginDescriptor(TestDescriptor()));
    assert(BuiltInPluginCount() == 1);
    assert(TestProvider().networkIdentity == NetworkNetIso);

    PluginState state;
    assert(AddPlugin(state, "netiso", "Test network plugin", "Test provider", "1.0.0") == 0);
    assert(SetEnabled(state, 0, "yes"));

    assert(Test("Hdd1:\\Games\\Example", state).action == NotHandled);
    assert(Test("Usb0:\\Games\\Example", state).action == NotHandled);
    assert(Test("Hdd1:\\NetISO-backup\\Example", state).action == NotHandled);
    assert(fileChecks == 0);
    LaunchPlan plan = Test("Hdd1:\\NetISO\\Example", state);
    assert(plan.action == LaunchDefaultXex);
    assert(strcmp(plan.executable, "Hdd1:\\NetISO\\Example\\default.xex") == 0);
    assert(strcmp(plan.provider, "netiso") == 0);
    assert(plan.networkIdentity == NetworkNetIso);
    assert(!plan.offline);
    assert(Test("hdd1:\\netiso\\Example", state).action == LaunchDefaultXex);

    // Offline network provider: blocked with a clear message, no file reads,
    // no launch attempted. Reachable again launches as before.
    Request network = { "Hdd1:\\NetISO\\Example" };
    Services offline = { TestFile, TestReach };
    reachable = false;
    int readsBefore = fileChecks;
    int probesBefore = probes;
    LaunchPlan offlinePlan = ResolveBuiltInLaunch(network, offline, state);
    assert(offlinePlan.action == BlockLaunch);
    assert(offlinePlan.offline);
    assert(offlinePlan.networkIdentity == NetworkNetIso);
    assert(offlinePlan.provider && strcmp(offlinePlan.provider, "netiso") == 0);
    assert(offlinePlan.reason && strstr(offlinePlan.reason, "offline") != 0);
    assert(fileChecks == readsBefore);
    assert(probes == probesBefore + 1);
    reachable = true;
    LaunchPlan onlinePlan = ResolveBuiltInLaunch(network, offline, state);
    assert(onlinePlan.action == LaunchDefaultXex);
    assert(!onlinePlan.offline);
    assert(fileChecks > readsBefore);

    // Disabled provider stays blocked before any probe or file read, even
    // while offline.
    PluginState disabled;
    assert(AddPlugin(disabled, "netiso", "Test network plugin", "Test provider", "1.0.0") == 0);
    reachable = false;
    probesBefore = probes;
    readsBefore = fileChecks;
    LaunchPlan disabledPlan = ResolveBuiltInLaunch(network, offline, disabled);
    assert(disabledPlan.action == BlockLaunch);
    assert(!disabledPlan.offline);
    assert(disabledPlan.reason && strstr(disabledPlan.reason, "disabled") != 0);
    assert(probes == probesBefore);
    assert(fileChecks == readsBefore);
    reachable = true;

    // Descriptor and provider network identities must agree.
    const PluginDescriptor *plugins = BuiltInPlugins();
    PluginDescriptor mismatch = plugins[0];
    mismatch.networkIdentity = NetworkNone;
    mismatch.networkName = 0;
    bool oneEnabled[] = { true };
    Services fileOnly = { TestFile, 0 };
    LaunchPlan mismatchPlan = ResolveManagedLaunch(network, fileOnly, &mismatch, oneEnabled, 1);
    assert(mismatchPlan.action == BlockLaunch);
    assert(mismatchPlan.reason && strstr(mismatchPlan.reason, "network-provider identity") != 0);

    configPresent = false;
    assert(Test("Hdd1:\\NetISO\\Example", state).action == BlockLaunch);
    configPresent = true;
    executablePresent = false;
    assert(Test("Hdd1:\\NetISO\\Example", state).action == BlockLaunch);
    executablePresent = true;

    const int before = fileChecks;
    assert(Test("Hdd1:\\NetISO\\", state).action == BlockLaunch);
    assert(Test("Hdd1:\\NetISO\\A/B", state).action == BlockLaunch);
    assert(Test("Hdd1:\\NetISO\\A:*", state).action == BlockLaunch);
    assert(Test("Hdd1:\\NetISO\\A.", state).action == BlockLaunch);
    assert(Test("Hdd1:\\NetISO\\A ", state).action == BlockLaunch);
    assert(fileChecks == before);

    char longPath[700];
    strcpy(longPath, "Hdd1:\\NetISO\\");
    memset(longPath + strlen(longPath), 'a', 650);
    longPath[sizeof("Hdd1:\\NetISO\\") - 1 + 650] = '\0';
    assert(Test(longPath, state).action == BlockLaunch);

    Request request = { "Hdd1:\\NetISO\\Example" };
    Services services = { TestFile, 0 };
    LaunchProvider p[2] = { TestProvider(), TestProvider() };
    assert(ResolveLaunch(request, services, p, 2).action == BlockLaunch);
    p[0].version++;
    assert(ResolveLaunch(request, services, p, 1).action == NotHandled);
    p[0] = TestProvider();
    p[0].size--;
    assert(ResolveLaunch(request, services, p, 1).action == NotHandled);
    p[0] = TestProvider();
    p[0].networkIdentity = NetworkIdentityCount;
    assert(ResolveLaunch(request, services, p, 1).action == NotHandled);
    Services noFiles = { 0, 0 };
    p[0] = TestProvider();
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
