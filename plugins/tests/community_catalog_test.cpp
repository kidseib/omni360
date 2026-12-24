// SPDX-License-Identifier: AGPL-3.0-only
#include "../catalog/CommunityCatalog.h"
#include <assert.h>
#include <stdio.h>
#include <fstream>
#include <iterator>
using namespace OmniPlugins;

static char saved[32];
static bool Write(const char *key,const char *value)
{
    if(strcmp(key,"plugin-connectx: ")!=0) return false;
    strcpy(saved,value); return true;
}
static bool Read(const char *key,char *out,size_t capacity)
{
    if(strcmp(key,"plugin-connectx: ")!=0 || strlen(saved)>=capacity) return false;
    strcpy(out,saved); return true;
}
static bool Parse(const char *text,CommunityOffers &offers)
{
    return ParseCommunityCatalog(text,strlen(text),offers);
}
int main(int argc,char **argv)
{
    std::string url;
    assert(NormalizeCommunitySource("kidseib/omni360-community-plugins",url));
    assert(url=="https://raw.githubusercontent.com/kidseib/omni360-community-plugins/main/catalog.json");
    assert(NormalizeCommunitySource("kidseib/o360p",url));
    assert(url=="https://raw.githubusercontent.com/kidseib/omni360-community-plugins/main/catalog.json");
    assert(NormalizeCommunitySource("kidseib\\o360p",url));
    assert(url=="https://raw.githubusercontent.com/kidseib/omni360-community-plugins/main/catalog.json");
    assert(NormalizeCommunitySource("https://github.com/a/b",url));
    assert(url=="https://raw.githubusercontent.com/a/b/main/catalog.json");
    assert(NormalizeCommunitySource("https://raw.githubusercontent.com/a/b/ref/dir/file.json",url));
    const char *bad[]={"http://raw.githubusercontent.com/a/b/main/catalog.json",
        "https://raw.githubusercontent.com.evil/a/b/main/catalog.json",
        "https://raw.githubusercontent.com/a/b/main/../catalog.json",
        "https://raw.githubusercontent.com/a/b/main/catalog.json?token=secret",
        "https://raw.githubusercontent.com/a/b/main/%2e%2e/catalog.json",
        "https://raw.githubusercontent.com/a/b/main/a.xex",
        "https://raw.githubusercontent.com/a/b/catalog.json",
        "a/b/extra","a/b\nX","https://example.com/catalog.json","a/.."};
    for(size_t i=0;i<sizeof(bad)/sizeof(bad[0]);++i) assert(!NormalizeCommunitySource(bad[i],url));
    CommunityOffers offers;
    const char *good="{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[{\"id\":\"connectx\",\"version\":\"1.0.0\"},{\"id\":\"netiso\",\"version\":\"1.0.0\"},{\"id\":\"unknown\",\"version\":\"1.0.0\"}]}";
    assert(Parse(good,offers) && offers.count==2 && offers.skipped==1 && offers.match[PluginConnectX] && offers.match[PluginNetIso]);
    assert(!Parse("{\"schemaVersion\":1,\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[]}",offers));
    assert(!Parse("{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"native\",\"plugins\":[]}",offers));
    assert(!Parse("{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[{\"id\":\"connectx\",\"version\":\"1.0.0\",\"url\":\"x\"}]}",offers));
    assert(!Parse("{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[{\"id\":\"netiso\",\"version\":\"1.0.0\"},{\"id\":\"netiso\",\"version\":\"1.0.0\"}]}",offers));
    assert(Parse("{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[{\"id\":\"netiso\",\"version\":\"9.9.9\"}]}",offers) && offers.count==0);
    assert(!Parse("{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[]} trailing",offers));
    assert(!Parse("{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[{\"id\":\"netiso\\u0000\",\"version\":\"1.0.0\"}]}",offers));
    std::string huge(CommunityCatalogMax+1,' '); assert(!ParseCommunityCatalog(huge.c_str(),huge.size(),offers));
    assert(!Parse("[[[[[[[[[[]]]]]]]]]]",offers));
    assert(!ParseCommunityCatalog("{}",3,offers));
    PluginState state;
    assert(!ApplyPluginAction(state,PluginConnectX,InstallCommunityPlugin,Write));
    assert(ApplyPluginAction(state,PluginConnectX,InstallCommunityPlugin,Write,true));
    assert(state.community[PluginConnectX] && state.installed[PluginConnectX] && !state.enabled[PluginConnectX]);
    assert(strcmp(saved,"community-off")==0);
    assert(!ApplyPluginAction(state,PluginConnectX,EnablePlugin,Write));
    assert(ApplyPluginAction(state,PluginConnectX,EnablePlugin,Write,true));
    assert(strcmp(saved,"community-on")==0);
    PluginState reload; LoadPluginSettings(reload,Read);
    assert(reload.community[PluginConnectX] && reload.enabled[PluginConnectX]);
    PluginState masked=reload; MaskCommunityPlugins(masked,false);
    assert(masked.installed[PluginConnectX] && !masked.enabled[PluginConnectX]);
    assert(!ApplyPluginAction(masked,PluginConnectX,EnablePlugin,Write));
    assert(ApplyPluginAction(reload,PluginConnectX,DisablePlugin,Write));
    assert(ApplyPluginAction(reload,PluginConnectX,UninstallPlugin,Write));
    assert(!reload.community[PluginConnectX] && !reload.installed[PluginConnectX]);
    if(argc>1)
    {
        std::ifstream in(argv[1],std::ios::binary);
        assert(in);
        std::string actual((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        assert(ParseCommunityCatalog(actual.c_str(),actual.size(),offers));
        assert(offers.count==BuiltinPluginCount && offers.skipped==0);
        puts("Published catalog matches all four compiled providers");
    }
    puts("Community source/catalog parser and installation state passed");
}
