// SPDX-License-Identifier: AGPL-3.0-only
#include "../PluginRegistry.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
using namespace OmniPlugins;

static int reads = 0;
static bool HasFile(const char *) { ++reads; return true; }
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
    assert(!state.enabled[PluginNetIso] && !state.enabled[PluginDiagnostics]);
    const Services services = { HasFile };
    const Request local = { "Hdd1:\\Games\\Example" };
    const Request network = { "Hdd1:\\NetISO\\Example" };
    assert(!ManagedFolder(local, plugins, BuiltinPluginCount));
    assert(ManagedFolder(network, plugins, BuiltinPluginCount));
    assert(ResolveBuiltInLaunch(local, services, state).action == NotHandled);
    assert(ResolveBuiltInLaunch(network, services, state).action == BlockLaunch);
    assert(reads == 0);
    assert(SetEnabled(state, PluginNetIso, "yes"));
    assert(ResolveBuiltInLaunch(network, services, state).action == LaunchDefaultXex);
    assert(reads == 2);
    assert(SetEnabled(state, PluginNetIso, "off"));
    assert(ResolveBuiltInLaunch(network, services, state).action == BlockLaunch);
    assert(reads == 2);
    assert(SetEnabled(state, PluginNetIso, "invalid"));
    assert(!state.enabled[PluginNetIso]);
    assert(!SetEnabled(state, -1, "yes"));
    assert(!SetEnabled(state, BuiltinPluginCount, "yes"));

    assert(!RunDiagnostic(plugins[PluginDiagnostics], state.enabled[PluginDiagnostics]).passed);
    assert(SetEnabled(state, PluginDiagnostics, "yes"));
    assert(RunDiagnostic(plugins[PluginDiagnostics], state.enabled[PluginDiagnostics]).passed);
    assert(!RunDiagnostic(plugins[PluginNetIso], true).passed);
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
