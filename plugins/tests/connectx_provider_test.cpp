// SPDX-License-Identifier: AGPL-3.0-only
#include "../PluginRegistry.h"
#include <assert.h>
#include <stdio.h>
using namespace OmniPlugins;
static int reads, probes;
static bool mounted, present, netOnline;
static char saved[8];
static bool File(const char *path) {
    ++reads;
    return present && (strcmp(path,"ConX:\\Games\\Test\\default.xex")==0 ||
        strcmp(path,"Hdd1:\\NetISO\\Test\\default.xex")==0 ||
        strcmp(path,"Hdd1:\\NetISO\\Test\\netiso.cfg")==0);
}
static bool Reach(unsigned id) { ++probes; return id==NetworkConnectX ? mounted : netOnline; }
static bool Write(const char *key,const char *value) {
    if(strcmp(key,"plugin-connectx: ")!=0) return false;
    strcpy(saved,value); return true;
}
static bool Read(const char *key,char *out,size_t size) {
    if(strcmp(key,"plugin-connectx: ")!=0 || size<=strlen(saved)) return false;
    strcpy(out,saved); return true;
}
int main() {
    PluginState state;
    Services services={File,Reach};
    Request game={"ConX:\\Games\\Test"}, iso={"Hdd1:\\NetISO\\Test"}, local={"Hdd1:\\Games\\Test"};
    assert(!state.enabled[PluginConnectX]);
    assert(ResolveBuiltInLaunch(game,services,state).action==BlockLaunch);
    assert(reads==0 && probes==0);
    assert(SetEnabled(state,PluginConnectX,"yes"));
    assert(SavePluginEnabled(PluginConnectX,state,Write));
    PluginState reloaded; LoadPluginSettings(reloaded,Read);
    assert(reloaded.enabled[PluginConnectX] && !reloaded.enabled[PluginNetIso]);
    LaunchPlan plan=ResolveBuiltInLaunch(game,services,reloaded);
    assert(plan.action==BlockLaunch && plan.offline && plan.networkIdentity==NetworkConnectX && reads==0);
    mounted=true;
    assert(ResolveBuiltInLaunch(game,services,reloaded).action==BlockLaunch);
    present=true;
    plan=ResolveBuiltInLaunch(game,services,reloaded);
    assert(plan.action==LaunchDefaultXex && strcmp(plan.executable,"ConX:\\Games\\Test\\default.xex")==0);
    assert(ResolveBuiltInLaunch(local,services,reloaded).action==NotHandled);
    assert(ResolveBuiltInLaunch(iso,services,reloaded).action==BlockLaunch);
    SetEnabled(reloaded,PluginNetIso,"yes");
    assert(ResolveBuiltInLaunch(iso,services,reloaded).offline);
    netOnline=true;
    assert(ResolveBuiltInLaunch(iso,services,reloaded).action==LaunchDefaultXex);
    assert(NetworkManagedFolder(game,BuiltInPlugins(),BuiltinPluginCount));
    assert(NetworkManagedFolder(iso,BuiltInPlugins(),BuiltinPluginCount));
    assert(!NetworkManagedFolder(local,BuiltInPlugins(),BuiltinPluginCount));
    const char *bad[]={"ConX:","ConX:\\","ConX:\\..\\Test","ConX:\\Games\\\\Test","ConX:Games","ConX:\\Games\\Test.","ConX:\\Games\\Test ","ConX:\\Games/Bad"};
    for(size_t i=0;i<sizeof(bad)/sizeof(bad[0]);++i) {
        Request invalid={bad[i]}; assert(ResolveBuiltInLaunch(invalid,services,reloaded).action==BlockLaunch);
    }
    assert(IsConnectXScanRoot("ConX:") && IsConnectXScanRoot("ConX:\\") && IsConnectXScanRoot(game.folder));
    assert(IsConnectXScanRoot("ConnX:") && IsConnectXScanRoot("ConnX:\\") &&
           IsConnectXGameFolder("ConnX:\\Games\\Test"));
    assert(!IsConnectXScanRoot("ConX:Games") && !IsConnectXScanRoot("ConnX:Games"));
    const char *badConn[]={"ConnX:","ConnX:\\","ConnX:\\..\\Test","ConnX:\\Games\\\\Test","ConnX:Games"};
    for(size_t i=0;i<sizeof(badConn)/sizeof(badConn[0]);++i) {
        Request invalid={badConn[i]}; assert(ResolveBuiltInLaunch(invalid,services,reloaded).action==BlockLaunch);
    }
    char file[PathCapacity]; assert(!ChildFile(game.folder,"default.xex",file,sizeof(file)));
    assert(PrivateIPv4("192.168.1.10") && PrivateIPv4("10.7.0.1") && PrivateIPv4("172.31.0.1"));
    assert(!PrivateIPv4("172.32.0.1") && !PrivateIPv4("8.8.8.8") && !PrivateIPv4("10.01.0.1") && !PrivateIPv4("10.0.0.256") && !PrivateIPv4("10.0.0.1:4323"));
    char directory[PathCapacity], pattern[PathCapacity];
    assert(ConnectXProbePaths("ConX:",directory,pattern,sizeof(directory)));
    assert(strcmp(directory,"ConX:\\")==0 && strcmp(pattern,"ConX:\\*")==0);
    assert(ConnectXProbePaths("ConX:\\",directory,pattern,sizeof(directory)));
    assert(strcmp(pattern,"ConX:\\*")==0);
    assert(ConnectXProbePaths("ConX:\\Games",directory,pattern,sizeof(directory)));
    assert(strcmp(directory,"ConX:\\Games")==0 && strcmp(pattern,"ConX:\\Games\\*")==0);
    assert(ConnectXProbePaths("ConnX:",directory,pattern,sizeof(directory)));
    assert(strcmp(directory,"ConnX:\\")==0 && strcmp(pattern,"ConnX:\\*")==0);
    assert(ConnectXProbePaths("ConnX:\\Games",directory,pattern,sizeof(directory)));
    assert(strcmp(directory,"ConnX:\\Games")==0 && strcmp(pattern,"ConnX:\\Games\\*")==0);
    assert(!ConnectXProbePaths("ConnX:\\..\\Games",directory,pattern,sizeof(directory)));
    assert(!ConnectXProbePaths("ConX:\\..\\Games",directory,pattern,sizeof(directory)));
    assert(!ConnectXProbePaths("ConX:\\Games",directory,pattern,5));
    puts("ConnectX and NetISO provider regression passed");
}
