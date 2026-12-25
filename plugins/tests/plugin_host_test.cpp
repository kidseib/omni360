// SPDX-License-Identifier: AGPL-3.0-only
// Plugin host tests: records installed from a source, settings persistence,
// offline policy, library rules and descriptor registration.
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

static bool TestClaims(const Request &request)
{
    const char *root = "Hdd1:\\NetISO\\";
    return StartsWithNoCase(request.folder, root) ||
           (StartsWithNoCase(request.folder, "Hdd1:\\NetISO") &&
            strlen(request.folder) == strlen(root) - 1);
}
static Decision TestPrepare(const Request &request, const Services &)
{
    if (!TestClaims(request) || !IsLocalFolder(request.folder) ||
        strchr(request.folder + strlen("Hdd1:\\NetISO\\"), '\\'))
        return Decide(BlockLaunch, "invalid NetISO tile folder");
    return Decide(LaunchDefaultXex, 0);
}
static LaunchProvider TestProvider()
{
    LaunchProvider p = { LaunchProviderVersion, sizeof(LaunchProvider), "netiso", TestPrepare, NetworkNetIso };
    return p;
}
static PluginDescriptor TestDescriptor()
{
    PluginDescriptor d;
    memset(&d, 0, sizeof(d));
    d.version = PluginSdkVersion;
    d.size = sizeof(PluginDescriptor);
    d.id = "netiso";
    d.name = "Network games (NetISO)";
    d.description = "Test provider";
    d.settingKey = "plugin-netiso: ";
    d.enabledByDefault = false;
    d.claims = TestClaims;
    d.launchProvider = TestProvider;
    d.networkIdentity = NetworkNetIso;
    d.networkName = "NetISO";
    return d;
}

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
            if (valueLen >= outSize) valueLen = outSize - 1;
            memcpy(out, at + keyLen, valueLen);
            out[valueLen] = '\0';
            return true;
        }
        if (end == NULL) break;
        at = end + 1;
    }
    return false;
}
static bool FailWrite(const char *, const char *) { return false; }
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
        if (end == NULL) break;
        at = end + 1;
    }
    if (!replaced)
        sprintf(next + strlen(next), "%s%s\n", key, value);
    strcpy(fakeSettings, next);
    return true;
}

static PluginState Fresh(const char *id)
{
    PluginState s;
    AddPlugin(s, id, "Network games (NetISO)", "Test provider", "1.0.0");
    return s;
}

static LaunchProvider BadFactory()
{
    LaunchProvider p = TestProvider();
    p.version++;
    return p;
}
static Decision Decline(const Request &, const Services &) { return Decide(NotHandled, 0); }
static LaunchProvider DeclineFactory()
{
    LaunchProvider p = TestProvider();
    p.prepare = Decline;
    return p;
}

int main()
{
    ClearPluginDescriptors();
    assert(BuiltInPluginCount() == 0);
    assert(RegisterPluginDescriptor(TestDescriptor()));
    assert(BuiltInPluginCount() == 1);
    const PluginDescriptor *plugins = BuiltInPlugins();
    assert(ValidDescriptor(plugins[0]));

    PluginState state = Fresh("netiso");
    assert(state.count == 1 && !state.plugins[0].enabled && !state.plugins[0].installed);
    const Services services = { HasFile, 0 };
    const Request local = { "Hdd1:\\Games\\Example" };
    const Request network = { "Hdd1:\\NetISO\\Example" };
    assert(!ManagedFolder(local, plugins, 1));
    assert(ManagedFolder(network, plugins, 1));
    assert(ResolveBuiltInLaunch(local, services, state).action == NotHandled);
    assert(ResolveBuiltInLaunch(network, services, state).action == BlockLaunch);
    assert(reads == 0 && probes == 0);
    assert(SetEnabled(state, 0, "yes"));
    assert(ResolveBuiltInLaunch(network, services, state).action == LaunchDefaultXex);
    assert(reads == 1 && probes == 0);
    assert(SetEnabled(state, 0, "off"));
    assert(ResolveBuiltInLaunch(network, services, state).action == BlockLaunch);
    assert(reads == 1 && probes == 0);
    assert(SetEnabled(state, 0, "invalid"));
    assert(!state.plugins[0].enabled);
    assert(!SetEnabled(state, -1, "yes"));
    assert(!SetEnabled(state, 1, "yes"));

    // Explicit network-provider identity and network library helpers.
    assert(IsNetworkPlugin(plugins[0]));
    assert(plugins[0].networkIdentity == NetworkNetIso);
    assert(strcmp(plugins[0].networkName, "NetISO") == 0);
    unsigned identity = NetworkNone;
    const char *networkName = 0;
    assert(NetworkIdentityForFolder(network, plugins, 1, &identity, &networkName));
    assert(identity == NetworkNetIso && strcmp(networkName, "NetISO") == 0);
    assert(!NetworkManagedFolder(local, plugins, 1));
    const Request netRoot = { "Hdd1:\\NetISO" };
    const Request netRootCase = { "hdd1:\\netiso" };
    assert(NetworkManagedFolder(netRoot, plugins, 1));
    assert(NetworkManagedFolder(netRootCase, plugins, 1));

    // Offline tile: blocked with a clear message before any file check or
    // reachability probe per tile; enabled and reachable works again.
    Services probed = { HasFile, ProbeReach };
    assert(SetEnabled(state, 0, "yes"));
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
    PluginState offState = Fresh("netiso");
    probesBefore = probes;
    readsBefore = reads;
    LaunchPlan disabledOffline = ResolveBuiltInLaunch(network, probed, offState);
    assert(disabledOffline.action == BlockLaunch && !disabledOffline.offline);
    assert(probes == probesBefore && reads == readsBefore);

    // Enable/disable persistence across a simulated relaunch.
    fakeSettings[0] = '\0';
    PluginState fresh = Fresh("netiso");
    LoadPluginSettings(fresh, FakeRead);
    assert(!fresh.plugins[0].enabled && strcmp(fresh.plugins[0].version, "1.0.0") == 0);
    fresh.plugins[0].enabled = true;
    LoadPluginSettings(fresh, 0);
    assert(!fresh.plugins[0].enabled);
    strcpy(fakeSettings, "plugin-netiso: ye\n");
    PluginState malformed = Fresh("netiso");
    LoadPluginSettings(malformed, FakeRead);
    assert(!malformed.plugins[0].enabled);
    strcpy(fakeSettings, "plugin-netiso: on\n");
    LoadPluginSettings(malformed, FakeRead);
    assert(malformed.plugins[0].enabled);
    fakeSettings[0] = '\0';
    assert(SetEnabled(fresh, 0, "yes"));
    assert(SavePluginEnabled(fresh, 0, FakeWrite));
    assert(strstr(fakeSettings, "plugin-netiso: yes") != 0);
    PluginState relaunched = Fresh("netiso");
    LoadPluginSettings(relaunched, FakeRead);
    assert(relaunched.plugins[0].enabled);
    assert(ResolveBuiltInLaunch(network, services, relaunched).action == LaunchDefaultXex);
    relaunched.plugins[0].enabled = false;
    assert(SavePluginEnabled(relaunched, 0, FakeWrite));
    assert(strstr(fakeSettings, "plugin-netiso: off") != 0);
    PluginState later = Fresh("netiso");
    LoadPluginSettings(later, FakeRead);
    assert(!later.plugins[0].enabled);
    assert(!SavePluginEnabled(fresh, 99, FakeWrite));
    assert(!SavePluginEnabled(fresh, 0, 0));
    assert(!SavePluginEnabled(fresh, 0, FailWrite));

    // A second plugin record is independent and has its own settings key.
    PluginState two = Fresh("netiso");
    assert(AddPlugin(two, "connectx", "ConnectX", "Test", "1.0.0") == 1);
    assert(FindPlugin(two, "connectx") == 1 && FindPlugin(two, "missing") < 0);
    assert(!ValidPluginId("Bad Id"));
    assert(AddPlugin(two, "Bad Id") < 0);
    assert(strcmp(two.plugins[0].id, two.plugins[1].id) != 0);

    // Local copy wins over a network tile of the same release.
    CopySlot net = { 0x4D5307E6UL, 0x1234, 1, true };
    CopySlot disk = { 0x4D5307E6UL, 0x1234, 1, false };
    assert(PreferLocalNetworkCopy(net, disk) == CopyReplaceListedWithCandidate);
    assert(PreferLocalNetworkCopy(disk, net) == CopyKeepListed);
    assert(PreferLocalNetworkCopy(net, net) == CopyKeepBoth);
    CopySlot otherRelease = { 0x4D5307E6UL, 0x9999, 1, false };
    assert(PreferLocalNetworkCopy(net, otherRelease) == CopyKeepBoth);
    CopySlot folderNoMedia = { 0x4D5307E6UL, 0, 0, false };
    assert(PreferLocalNetworkCopy(net, folderNoMedia) == CopyReplaceListedWithCandidate);
    assert(PreferLocalNetworkCopy(folderNoMedia, net) == CopyKeepListed);

    // Host-level rejections: duplicate claim, bad provider, declining provider.
    PluginDescriptor duplicates[] = { plugins[0], plugins[0] };
    bool yes[] = { true, true };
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
