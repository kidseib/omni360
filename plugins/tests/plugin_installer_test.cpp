// SPDX-License-Identifier: AGPL-3.0-only
// Plugin record lifecycle: plugins come from catalog sources, not compiled in.
#include "../PluginRegistry.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
using namespace OmniPlugins;

static char keys[16][80];
static char values[16][80];
static int keyCount = 0;
static int writes = 0;
static bool fail = false;

static int FindKey(const char *key)
{
    for (int i = 0; i < keyCount; ++i)
        if (strcmp(keys[i], key) == 0) return i;
    return -1;
}
static bool Write(const char *key, const char *value)
{
    ++writes;
    if (fail) return false;
    int i = FindKey(key);
    if (i < 0)
    {
        if (keyCount >= 16) return false;
        i = keyCount++;
        strcpy(keys[i], key);
    }
    strcpy(values[i], value);
    return true;
}
static bool Read(const char *key, char *out, size_t capacity)
{
    const int i = FindKey(key);
    if (i < 0 || !values[i][0]) return false;
    if (strlen(values[i]) >= capacity) return false;
    strcpy(out, values[i]);
    return true;
}
static bool Has(const char *key, const char *value)
{
    const int i = FindKey(key);
    return i >= 0 && strcmp(values[i], value) == 0;
}

static PluginState Fresh()
{
    PluginState s;
    AddPlugin(s, "netiso", "Network games (NetISO)", "Test", "1.0.0");
    AddPlugin(s, "connectx", "Network games (ConnectX)", "Test", "1.0.0");
    return s;
}

int main()
{
    PluginState state = Fresh();
    assert(state.count == 2);
    LoadPluginSettings(state, Read);
    for (int i = 0; i < state.count; ++i)
    {
        assert(ValidPluginIndex(state, i));
        assert(!ApplyPluginAction(state, i, InstallPlugin, Write));
        assert(!ApplyPluginAction(state, i, EnablePlugin, Write, true));
        assert(!state.plugins[i].installed && !state.plugins[i].enabled);
        for (int j = i + 1; j < state.count; ++j)
        {
            assert(strcmp(state.plugins[i].id, state.plugins[j].id) != 0);
            assert(strcmp(state.plugins[i].id, state.plugins[j].id) == 0 ? false : true);
        }
    }
    assert(!ApplyPluginAction(state, -1, InstallPlugin, Write));
    assert(!ApplyPluginAction(state, 2, InstallPlugin, Write));
    assert(!ApplyPluginAction(state, 1, EnablePlugin, Write, true));
    assert(!ApplyPluginAction(state, 1, UninstallPlugin, Write));
    assert(!ApplyPluginAction(state, 1, InstallCommunityPlugin, Write, false));
    assert(!ApplyPluginAction(state, 1, InstallCommunityPlugin, 0));
    assert(writes == 0);

    // No compiled descriptors: resolution leaves every folder unclaimed.
    Services services = { 0, 0 };
    Request con = { "ConX:\\Games\\Example" };
    Request net = { "Hdd1:\\NetISO\\Example" };
    assert(ResolveBuiltInLaunch(net, services, state).action == NotHandled);
    assert(ResolveBuiltInLaunch(con, services, state).action == NotHandled);

    fail = true;
    assert(!ApplyPluginAction(state, 1, InstallCommunityPlugin, Write, true, "1.0.0"));
    assert(!state.plugins[1].installed && !state.plugins[1].enabled);
    fail = false;
    assert(ApplyPluginAction(state, 1, InstallCommunityPlugin, Write, true, "1.0.0"));
    assert(state.plugins[1].installed && !state.plugins[1].enabled);
    assert(Has("plugin-connectx: ", "community-off"));
    assert(Has("plugin-connectx-version: ", "1.0.0"));
    assert(!ApplyPluginAction(state, 1, InstallCommunityPlugin, Write, true, "1.0.0"));
    PluginState reload = Fresh();
    LoadPluginSettings(reload, Read);
    assert(reload.plugins[1].installed && !reload.plugins[1].enabled);
    fail = true;
    assert(!ApplyPluginAction(reload, 1, EnablePlugin, Write, true));
    fail = false;
    assert(!reload.plugins[1].enabled);
    assert(ApplyPluginAction(reload, 1, EnablePlugin, Write, true));
    assert(Has("plugin-connectx: ", "community-on"));
    assert(ApplyPluginAction(reload, 0, InstallCommunityPlugin, Write, true, "1.0.0"));
    assert(ApplyPluginAction(reload, 0, EnablePlugin, Write, true));
    PluginState again = Fresh();
    LoadPluginSettings(again, Read);
    assert(again.plugins[1].enabled && again.plugins[0].enabled);

    // Update: only installed plugins, only with community sources allowed and
    // a different version; persists in the version key and keeps the state.
    PluginState notInstalled = Fresh();
    assert(!ApplyPluginAction(notInstalled, 1, UpdatePlugin, Write, true, "1.0.1"));
    fail = true;
    assert(!ApplyPluginAction(again, 1, UpdatePlugin, Write, true, "1.0.1"));
    fail = false;
    assert(strcmp(again.plugins[1].version, "1.0.0") == 0);
    assert(!ApplyPluginAction(again, 1, UpdatePlugin, Write, true, "1.0.0"));
    assert(!ApplyPluginAction(again, 1, UpdatePlugin, Write, true, "bad"));
    assert(ApplyPluginAction(again, 1, UpdatePlugin, Write, true, "1.0.1"));
    assert(strcmp(again.plugins[1].version, "1.0.1") == 0);
    PluginState updated = Fresh();
    LoadPluginSettings(updated, Read);
    assert(strcmp(updated.plugins[1].version, "1.0.1") == 0 && updated.plugins[1].enabled);
    fail = true;
    assert(!ApplyPluginAction(again, 1, DisablePlugin, Write));
    fail = false;
    assert(again.plugins[1].enabled);
    assert(ApplyPluginAction(again, 1, DisablePlugin, Write));
    fail = true;
    assert(!ApplyPluginAction(again, 1, UninstallPlugin, Write));
    fail = false;
    assert(again.plugins[1].installed && !again.plugins[1].enabled);
    assert(ApplyPluginAction(again, 1, UninstallPlugin, Write));
    assert(!again.plugins[1].installed && !again.plugins[1].enabled);
    assert(again.plugins[0].enabled);
    assert(Has("plugin-connectx: ", "not-installed"));
    PluginState removed = Fresh();
    LoadPluginSettings(removed, Read);
    assert(!removed.plugins[1].installed && removed.plugins[0].enabled);
    assert(strcmp(removed.plugins[1].version, "1.0.0") == 0);
    assert(ApplyPluginAction(again, 1, InstallCommunityPlugin, Write, true, "2.0.0"));
    assert(!again.plugins[1].enabled && strcmp(again.plugins[1].version, "2.0.0") == 0);

    // Legacy values migrate without changing the user's choices.
    for (int i = 0; i < again.count; ++i)
    {
        assert(SetEnabled(again, i, "yes") && again.plugins[i].installed && again.plugins[i].enabled);
        assert(SetEnabled(again, i, "off") && again.plugins[i].installed && !again.plugins[i].enabled);
        assert(SetEnabled(again, i, "bad") && !again.plugins[i].installed && !again.plugins[i].enabled);
    }
    PluginState masked = Fresh();
    LoadPluginSettings(masked, Read);
    MaskCommunityPlugins(masked, false);
    assert(!masked.plugins[0].enabled && !masked.plugins[1].enabled);
    assert(!ApplyPluginAction(masked, 0, EnablePlugin, Write));
    printf("Source plugin installer lifecycle passed\n");
    return 0;
}
