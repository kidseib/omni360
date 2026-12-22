// SPDX-License-Identifier: AGPL-3.0-only
#include "../PluginRegistry.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
using namespace OmniPlugins;

static int reads = 0;
static int probes = 0;
static bool reachable = true;
static bool HasFile(const char *) { ++reads; return true; }
static bool ProbeReach(unsigned identity) { ++probes; return identity == NetworkNetIso && reachable; }

// A tiny in-memory settings.txt substitute: one "key: value\n" line per
// plugin, with the same read/write rules the console uses.
static char fakeSettings[512];

static bool FakeRead(const char *key, char *out, size_t outSize)
{
    out[0] = '\0';
    const size_t keyLen = strlen(key);
    const char *at = fakeSettings;
    while (*at)
    {
        const char *end = strchr(at, '\n');
        const size_t lineLen = end != NULL ? (size_t)(end - at) : strlen(at);
        if (lineLen >= keyLen && strncmp(at, key, keyLen) == 0)
        {
            size_t valueLen = lineLen - keyLen;
            if (valueLen >= outSize)
                valueLen = outSize - 1;
            memcpy(out, at + keyLen, valueLen);
            out[valueLen] = '\0';
            return true;
        }
        if (end == NULL)
            break;
        at = end + 1;
    }
    return false;
}

static bool FakeWrite(const char *key, const char *value)
{
    char next[512];
    next[0] = '\0';
    bool replaced = false;
    const size_t keyLen = strlen(key);
    const char *at = fakeSettings;
    while (*at)
    {
        const char *end = strchr(at, '\n');
        const size_t lineLen = end != NULL ? (size_t)(end - at) + 1 : strlen(at);
        char line[160];
        size_t copyLen = lineLen < sizeof(line) - 1 ? lineLen : sizeof(line) - 1;
        memcpy(line, at, copyLen);
        line[copyLen] = '\0';
        if (lineLen >= keyLen && strncmp(at, key, keyLen) == 0)
        {
            sprintf(next + strlen(next), "%s%s\n", key, value);
            replaced = true;
        }
        else
            strcat(next, line);
        if (end == NULL)
            break;
        at = end + 1;
    }
    if (!replaced)
        sprintf(next + strlen(next), "%s%s\n", key, value);
    strcpy(fakeSettings, next);
    return true;
}

static LaunchProvider BadFactory()
{
    LaunchProvider p = NetIsoProvider();
    p.version++;
    return p;
}
static Decision Decline(const Request &, const Services &) { return Decide(NotHandled, 0); }
static LaunchProvider DeclineFactory()
{
    LaunchProvider p = NetIsoProvider();
    p.prepare = Decline;
    return p;
}

int main()
{
    PluginState state;
    const PluginDescriptor *plugins = BuiltInPlugins();
    assert(ValidDescriptor(plugins[PluginNetIso]));
    assert(ValidDescriptor(plugins[PluginDiagnostics]));
    assert(ValidDescriptor(plugins[PluginExample]));
    assert(!state.enabled[PluginNetIso] && !state.enabled[PluginDiagnostics] && !state.enabled[PluginExample]);
    const Services services = { HasFile, 0 };
    const Request local = { "Hdd1:\\Games\\Example" };
    const Request network = { "Hdd1:\\NetISO\\Example" };
    const Request sample = { "Hdd1:\\ExamplePlugin\\Demo" };
    assert(!ManagedFolder(local, plugins, BuiltinPluginCount));
    assert(ManagedFolder(network, plugins, BuiltinPluginCount));
    assert(ResolveBuiltInLaunch(local, services, state).action == NotHandled);
    assert(ResolveBuiltInLaunch(network, services, state).action == BlockLaunch);
    assert(reads == 0 && probes == 0);
    assert(SetEnabled(state, PluginNetIso, "yes"));
    assert(ResolveBuiltInLaunch(network, services, state).action == LaunchDefaultXex);
    assert(reads == 2 && probes == 0);
    assert(SetEnabled(state, PluginNetIso, "off"));
    assert(ResolveBuiltInLaunch(network, services, state).action == BlockLaunch);
    assert(reads == 2 && probes == 0);
    assert(SetEnabled(state, PluginNetIso, "invalid"));
    assert(!state.enabled[PluginNetIso]);
    assert(!SetEnabled(state, -1, "yes"));
    assert(!SetEnabled(state, BuiltinPluginCount, "yes"));

    // Explicit network-provider identity.
    assert(IsNetworkPlugin(plugins[PluginNetIso]));
    assert(!IsNetworkPlugin(plugins[PluginDiagnostics]));
    assert(!IsNetworkPlugin(plugins[PluginExample]));
    assert(plugins[PluginNetIso].networkIdentity == NetworkNetIso);
    assert(strcmp(plugins[PluginNetIso].networkName, "NetISO") == 0);
    unsigned identity = NetworkNone;
    const char *networkName = 0;
    assert(NetworkIdentityForFolder(network, plugins, BuiltinPluginCount, &identity, &networkName));
    assert(identity == NetworkNetIso && strcmp(networkName, "NetISO") == 0);
    assert(NetworkManagedFolder(network, plugins, BuiltinPluginCount));
    assert(!NetworkManagedFolder(local, plugins, BuiltinPluginCount));
    assert(!NetworkManagedFolder(sample, plugins, BuiltinPluginCount));

    // Offline tile: blocked with a clear message before any file check or
    // reachability probe per tile; enabled and reachable works again.
    Services probed = { HasFile, ProbeReach };
    assert(SetEnabled(state, PluginNetIso, "yes"));
    reachable = false;
    int readsBefore = reads;
    int probesBefore = probes;
    LaunchPlan offline = ResolveBuiltInLaunch(network, probed, state);
    assert(offline.action == BlockLaunch && offline.offline);
    assert(offline.provider && strcmp(offline.provider, "netiso") == 0);
    assert(offline.reason && strstr(offline.reason, "offline") != 0);
    assert(reads == readsBefore && probes == probesBefore + 1);
    reachable = true;
    LaunchPlan online = ResolveBuiltInLaunch(network, probed, state);
    assert(online.action == LaunchDefaultXex && !online.offline);
    assert(reads > readsBefore && probes == probesBefore + 2);
    // A disabled plugin never probes and stays blocked after relaunch.
    PluginState offState;
    probesBefore = probes;
    readsBefore = reads;
    LaunchPlan disabledOffline = ResolveBuiltInLaunch(network, probed, offState);
    assert(disabledOffline.action == BlockLaunch && !disabledOffline.offline);
    assert(probes == probesBefore && reads == readsBefore);

    // Enable/disable persistence across a simulated relaunch.
    fakeSettings[0] = '\0';
    PluginState fresh;
    LoadPluginSettings(fresh, FakeRead);
    assert(!fresh.enabled[PluginNetIso] && !fresh.enabled[PluginDiagnostics]);
    fresh.enabled[PluginNetIso] = true;
    assert(SavePluginEnabled(PluginNetIso, fresh, FakeWrite));
    assert(strstr(fakeSettings, "plugin-netiso: yes") != 0);
    PluginState relaunched;
    LoadPluginSettings(relaunched, FakeRead);
    assert(relaunched.enabled[PluginNetIso]);
    assert(ResolveBuiltInLaunch(network, services, relaunched).action == LaunchDefaultXex);
    relaunched.enabled[PluginNetIso] = false;
    assert(SavePluginEnabled(PluginNetIso, relaunched, FakeWrite));
    assert(strstr(fakeSettings, "plugin-netiso: off") != 0);
    PluginState later;
    LoadPluginSettings(later, FakeRead);
    assert(!later.enabled[PluginNetIso]);
    probesBefore = probes;
    readsBefore = reads;
    assert(ResolveBuiltInLaunch(network, probed, later).action == BlockLaunch);
    assert(probes == probesBefore && reads == readsBefore);
    // Each built-in has its own settings key.
    assert(strcmp(plugins[PluginNetIso].settingKey, plugins[PluginDiagnostics].settingKey) != 0);
    assert(strcmp(plugins[PluginDiagnostics].settingKey, plugins[PluginExample].settingKey) != 0);
    assert(strcmp(plugins[PluginNetIso].settingKey, plugins[PluginExample].settingKey) != 0);
    assert(!SavePluginEnabled(-1, fresh, FakeWrite));
    assert(!SavePluginEnabled(BuiltinPluginCount, fresh, FakeWrite));
    assert(!SavePluginEnabled(PluginNetIso, fresh, 0));

    // Local copy wins over a network tile of the same release.
    CopySlot net = { 0x4D5307E6UL, 0x1234, 1, true };
    CopySlot disk = { 0x4D5307E6UL, 0x1234, 1, false };
    assert(PreferLocalNetworkCopy(net, disk) == CopyReplaceListedWithCandidate);
    assert(PreferLocalNetworkCopy(disk, net) == CopyKeepListed);
    assert(PreferLocalNetworkCopy(net, net) == CopyKeepBoth);
    assert(PreferLocalNetworkCopy(disk, disk) == CopyKeepBoth);
    CopySlot otherTitle = { 0x4D5307E7UL, 0x1234, 1, false };
    CopySlot otherRelease = { 0x4D5307E6UL, 0x9999, 1, false };
    CopySlot otherDisc = { 0x4D5307E6UL, 0x1234, 2, false };
    CopySlot noTitle = { 0, 0, 0, false };
    assert(PreferLocalNetworkCopy(net, otherTitle) == CopyKeepBoth);
    assert(PreferLocalNetworkCopy(net, otherRelease) == CopyKeepBoth);
    assert(PreferLocalNetworkCopy(net, otherDisc) == CopyKeepBoth);
    assert(PreferLocalNetworkCopy(net, noTitle) == CopyKeepBoth);

    // Example plugin: registers, claims one path, and launches nothing.
    assert(ClaimsExample(sample));
    const Request sampleLower = { "hdd1:\\exampleplugin\\demo" };
    const Request sampleNested = { "Hdd1:\\ExamplePlugin\\Demo\\Extra" };
    assert(ClaimsExample(sampleLower));
    assert(!ClaimsExample(sampleNested));
    assert(!ClaimsExample(local));
    PluginState exampleState;
    assert(ResolveBuiltInLaunch(sample, services, exampleState).action == BlockLaunch);
    assert(SetEnabled(exampleState, PluginExample, "yes"));
    readsBefore = reads;
    LaunchPlan examplePlan = ResolveBuiltInLaunch(sample, services, exampleState);
    assert(examplePlan.action == BlockLaunch && !examplePlan.offline);
    assert(examplePlan.provider && strcmp(examplePlan.provider, "example") == 0);
    assert(examplePlan.reason && strstr(examplePlan.reason, "launches nothing") != 0);
    assert(reads == readsBefore);
    assert(ResolveBuiltInLaunch(local, services, exampleState).action == NotHandled);

    assert(!RunDiagnostic(plugins[PluginDiagnostics], state.enabled[PluginDiagnostics]).passed);
    assert(SetEnabled(state, PluginDiagnostics, "yes"));
    assert(RunDiagnostic(plugins[PluginDiagnostics], state.enabled[PluginDiagnostics]).passed);
    assert(!RunDiagnostic(plugins[PluginNetIso], true).passed);
    assert(RunDiagnostic(plugins[PluginExample], true).passed);
    assert(!RunDiagnostic(plugins[PluginExample], false).passed);
    assert(ResolveBuiltInLaunch(local, services, state).action == NotHandled);

    PluginDescriptor duplicates[] = {plugins[PluginNetIso], plugins[PluginNetIso]};
    bool yes[] = {true, true};
    assert(ResolveManagedLaunch(network, services, duplicates, yes, 2).action == BlockLaunch);
    duplicates[0].launchProvider = BadFactory;
    assert(ResolveManagedLaunch(network, services, duplicates, yes, 1).action == BlockLaunch);
    duplicates[0].launchProvider = DeclineFactory;
    assert(ResolveManagedLaunch(network, services, duplicates, yes, 1).action == BlockLaunch);
    duplicates[0].version++;
    assert(!ValidDescriptor(duplicates[0]));
    puts("Plugin host and diagnostic tests passed");
    return 0;
}
