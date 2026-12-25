// SPDX-License-Identifier: AGPL-3.0-only
#include "../PluginRegistry.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
using namespace OmniPlugins;

static char settings[BuiltinPluginCount][32];
static char versions[BuiltinPluginCount][24];
static int writes, fileReads, probes;
static bool fail;
static int VersionIndex(const char *key)
{
    for (int i=0;i<BuiltinPluginCount;++i)
    {
        char vkey[64];
        PluginVersionKey(BuiltInPlugins()[i].settingKey, vkey, sizeof(vkey));
        if (strcmp(key, vkey) == 0) return i;
    }
    return -1;
}
static bool Write(const char *key,const char *value)
{
    ++writes;
    if (fail) return false;
    for (int i=0;i<BuiltinPluginCount;++i)
        if (strcmp(key,BuiltInPlugins()[i].settingKey)==0)
        {
            assert(strlen(value)<sizeof(settings[i]));
            strcpy(settings[i],value);
            return true;
        }
    const int vi = VersionIndex(key);
    if (vi >= 0)
    {
        assert(strlen(value)<sizeof(versions[vi]));
        strcpy(versions[vi],value);
        return true;
    }
    return false;
}
static bool Read(const char *key,char *out,size_t capacity)
{
    for (int i=0;i<BuiltinPluginCount;++i)
        if (strcmp(key,BuiltInPlugins()[i].settingKey)==0 && *settings[i])
        {
            assert(strlen(settings[i])<capacity);
            strcpy(out,settings[i]);
            return true;
        }
    const int vi = VersionIndex(key);
    if (vi >= 0 && *versions[vi])
    {
        assert(strlen(versions[vi])<capacity);
        strcpy(out,versions[vi]);
        return true;
    }
    return false;
}
static bool BadRead(const char *,char *out,size_t capacity)
{
    if (capacity>4) strcpy(out,"yes");
    return false;
}
static bool IsFile(const char *) { ++fileReads; return true; }
static bool Reach(unsigned) { ++probes; return true; }

int main()
{
    const Services services={IsFile,Reach};
    const Request net={"Hdd1:\\NetISO\\Example"};
    const Request con={"ConX:\\Games\\Example"};
    const Request local={"Hdd1:\\Games\\Example"};
    PluginState state;
    LoadPluginSettings(state,Read);
    for (int i=0;i<BuiltinPluginCount;++i)
    {
        assert(ValidPluginIndex(i));
        assert(!ApplyPluginAction(state,i,InstallPlugin,Write));
        assert(!ApplyPluginAction(state,i,EnablePlugin,Write,true));
        assert(!state.installed[i] && !state.enabled[i]);
        for(int j=i+1;j<BuiltinPluginCount;++j)
        {
            assert(strcmp(CompiledPluginVersions()[i].id,CompiledPluginVersions()[j].id));
            assert(strcmp(BuiltInPlugins()[i].settingKey,BuiltInPlugins()[j].settingKey));
        }
    }
    assert(!ApplyPluginAction(state,-1,InstallPlugin,Write));
    assert(!ApplyPluginAction(state,BuiltinPluginCount,InstallPlugin,Write));
    assert(!ApplyPluginAction(state,PluginConnectX,EnablePlugin,Write,true));
    assert(!ApplyPluginAction(state,PluginConnectX,UninstallPlugin,Write));
    assert(!ApplyPluginAction(state,PluginConnectX,InstallCommunityPlugin,Write,false));
    assert(!ApplyPluginAction(state,PluginConnectX,InstallCommunityPlugin,0));
    assert(writes==0);
    assert(ResolveBuiltInLaunch(net,services,state).action==BlockLaunch);
    assert(ResolveBuiltInLaunch(con,services,state).action==BlockLaunch);
    assert(ResolveBuiltInLaunch(local,services,state).action==NotHandled);
    assert(fileReads==0 && probes==0);
    fail=true; assert(!ApplyPluginAction(state,PluginConnectX,InstallCommunityPlugin,Write,true));
    assert(!state.installed[PluginConnectX] && !state.enabled[PluginConnectX]);
    fail=false; assert(ApplyPluginAction(state,PluginConnectX,InstallCommunityPlugin,Write,true));
    assert(state.installed[PluginConnectX] && !state.enabled[PluginConnectX]);
    assert(strcmp(settings[PluginConnectX],"community-off")==0);
    assert(strcmp(versions[PluginConnectX],"1.0.0")==0);
    assert(!ApplyPluginAction(state,PluginConnectX,InstallCommunityPlugin,Write,true));
    PluginState reload; LoadPluginSettings(reload,Read);
    assert(reload.installed[PluginConnectX] && !reload.enabled[PluginConnectX]);
    assert(ResolveBuiltInLaunch(con,services,reload).action==BlockLaunch);
    assert(probes==0 && fileReads==0);
    fail=true; assert(!ApplyPluginAction(reload,PluginConnectX,EnablePlugin,Write,true));
    fail=false; assert(!reload.enabled[PluginConnectX]);
    assert(ApplyPluginAction(reload,PluginConnectX,EnablePlugin,Write,true));
    assert(ResolveBuiltInLaunch(con,services,reload).action==LaunchDefaultXex);
    assert(!ApplyPluginAction(reload,PluginConnectX,UninstallPlugin,Write));
    assert(ApplyPluginAction(reload,PluginNetIso,InstallCommunityPlugin,Write,true));
    assert(ApplyPluginAction(reload,PluginNetIso,EnablePlugin,Write,true));
    assert(ResolveBuiltInLaunch(net,services,reload).action==LaunchDefaultXex);
    PluginState again; LoadPluginSettings(again,Read);
    assert(again.enabled[PluginConnectX] && again.enabled[PluginNetIso]);
    // Update: only installed plugins, only with community sources allowed and
    // a different version; persists in the version key and keeps the state.
    PluginState notInstalled;
    assert(!ApplyPluginAction(notInstalled,PluginConnectX,UpdatePlugin,Write,true,"1.0.1"));
    fail=true; assert(!ApplyPluginAction(again,PluginConnectX,UpdatePlugin,Write,true,"1.0.1"));
    assert(strcmp(again.version[PluginConnectX],"1.0.0")==0);
    fail=false;
    assert(!ApplyPluginAction(again,PluginConnectX,UpdatePlugin,Write,true,"1.0.0"));
    assert(!ApplyPluginAction(again,PluginConnectX,UpdatePlugin,Write,true,"bad"));
    assert(ApplyPluginAction(again,PluginConnectX,UpdatePlugin,Write,true,"1.0.1"));
    assert(strcmp(again.version[PluginConnectX],"1.0.1")==0);
    assert(again.enabled[PluginConnectX]);
    PluginState updated; LoadPluginSettings(updated,Read);
    assert(strcmp(updated.version[PluginConnectX],"1.0.1")==0 && updated.enabled[PluginConnectX]);
    fail=true; assert(!ApplyPluginAction(again,PluginConnectX,DisablePlugin,Write));
    assert(again.enabled[PluginConnectX]);
    fail=false; assert(ApplyPluginAction(again,PluginConnectX,DisablePlugin,Write));
    fail=true; assert(!ApplyPluginAction(again,PluginConnectX,UninstallPlugin,Write));
    assert(again.installed[PluginConnectX] && !again.enabled[PluginConnectX]);
    fail=false; assert(ApplyPluginAction(again,PluginConnectX,UninstallPlugin,Write));
    assert(!again.installed[PluginConnectX] && !again.enabled[PluginConnectX]);
    assert(again.enabled[PluginNetIso]);
    assert(strcmp(settings[PluginConnectX],"not-installed")==0);
    LoadPluginSettings(again,Read);
    assert(!again.installed[PluginConnectX] && again.enabled[PluginNetIso]);
    assert(strcmp(again.version[PluginConnectX],"1.0.0")==0);
    int before=probes, beforeFiles=fileReads;
    assert(ResolveBuiltInLaunch(con,services,again).action==BlockLaunch);
    assert(probes==before && fileReads==beforeFiles);
    assert(ApplyPluginAction(again,PluginConnectX,InstallCommunityPlugin,Write,true,"2.0.0"));
    assert(!again.enabled[PluginConnectX]);
    assert(strcmp(again.version[PluginConnectX],"2.0.0")==0);
    for (int i=0;i<BuiltinPluginCount;++i)
    {
        assert(SetEnabled(again,i,"yes") && again.installed[i] && again.enabled[i]);
        assert(SetEnabled(again,i,"off") && again.installed[i] && !again.enabled[i]);
        assert(SetEnabled(again,i,"bad") && !again.installed[i] && !again.enabled[i]);
    }
    LoadPluginSettings(again,BadRead);
    for(int i=0;i<BuiltinPluginCount;++i) assert(!again.installed[i] && !again.enabled[i]);
    // Malformed version keys fall back to the compiled version.
    strcpy(settings[PluginConnectX],"community-on");
    strcpy(versions[PluginConnectX],"bad");
    PluginState badVersion; LoadPluginSettings(badVersion,Read);
    assert(strcmp(badVersion.version[PluginConnectX],"1.0.0")==0);
    // Even an inconsistent in-memory state cannot bypass the installation gate.
    again.enabled[PluginConnectX]=true;
    assert(ResolveBuiltInLaunch(con,services,again).action==BlockLaunch);
    puts("Source-only plugin installer lifecycle passed");
    return 0;
}
