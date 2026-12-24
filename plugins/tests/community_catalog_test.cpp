// SPDX-License-Identifier: AGPL-3.0-only
#include "../catalog/CommunityCatalog.h"
#include <assert.h>
#include <stdio.h>
#include <fstream>
#include <iterator>
using namespace OmniPlugins;

static char saved[32];
static char savedVersion[24];
static bool Write(const char *key,const char *value)
{
    if(strcmp(key,"plugin-connectx: ")==0) { strcpy(saved,value); return true; }
    if(strcmp(key,"plugin-connectx-version: ")==0) { strcpy(savedVersion,value); return true; }
    return false;
}
static bool Read(const char *key,char *out,size_t capacity)
{
    if(strcmp(key,"plugin-connectx: ")==0 && strlen(saved)<capacity) { strcpy(out,saved); return true; }
    if(strcmp(key,"plugin-connectx-version: ")==0 && strlen(savedVersion)<capacity) { strcpy(out,savedVersion); return true; }
    return false;
}
static bool Parse(const char *text,CommunityOffers &offers)
{
    return ParseCommunityCatalog(text,strlen(text),offers);
}
static bool ParseError(const char *text,const char *needle)
{
    CommunityOffers offers;
    std::string error;
    const bool ok=ParseCommunityCatalogDetailed(text,strlen(text),offers,&error);
    return !ok && error.find(needle)!=std::string::npos;
}
int main(int argc,char **argv)
{
    std::string url, reason;
    assert(NormalizeCommunitySource("kidseib/omni360-community-plugins",url));
    assert(url=="https://raw.githubusercontent.com/kidseib/omni360-community-plugins/main/catalog.json");
    assert(NormalizeCommunitySource("kidseib/o360p",url));
    assert(url=="https://raw.githubusercontent.com/kidseib/omni360-community-plugins/main/catalog.json");
    assert(NormalizeCommunitySource("kidseib\\o360p",url));
    assert(url=="https://raw.githubusercontent.com/kidseib/omni360-community-plugins/main/catalog.json");
    assert(NormalizeCommunitySource("kidseib\\omni360-community-plugins",url));
    assert(url=="https://raw.githubusercontent.com/kidseib/omni360-community-plugins/main/catalog.json");
    assert(NormalizeCommunitySource("  kidseib/o360p  ",url));
    assert(NormalizeCommunitySource("https://github.com/a/b",url));
    assert(url=="https://raw.githubusercontent.com/a/b/main/catalog.json");
    assert(NormalizeCommunitySource("github.com/a/b",url));
    assert(url=="https://raw.githubusercontent.com/a/b/main/catalog.json");
    assert(NormalizeCommunitySource("https://github.com/a/b/tree/dev",url));
    assert(url=="https://raw.githubusercontent.com/a/b/dev/catalog.json");
    assert(NormalizeCommunitySource("https://github.com/a/b/blob/dev/sub/catalog.json",url));
    assert(url=="https://raw.githubusercontent.com/a/b/dev/sub/catalog.json");
    assert(NormalizeCommunitySource("https://raw.githubusercontent.com/a/b/ref/dir/file.json",url));
    assert(NormalizeCommunitySource("a\\b\\dev\\catalog.json",url));
    // The owner's bad source name gives a clear reason, not a generic FAILED.
    assert(!NormalizeCommunitySource("maid\\catalog.json",url,&reason));
    assert(reason.find("owner/repository")!=std::string::npos);
    assert(!NormalizeCommunitySource("https://raw.githubusercontent.com/maid/catalog.json",url,&reason));
    assert(reason.find("branch")!=std::string::npos);
    assert(!NormalizeCommunitySource("http://raw.githubusercontent.com/a/b/main/catalog.json",url,&reason));
    assert(reason.find("https")!=std::string::npos);
    assert(!NormalizeCommunitySource("https://raw.githubusercontent.com/a/b/main/catalog.json?token=x",url,&reason));
    assert(reason.find("query")!=std::string::npos);
    assert(!NormalizeCommunitySource("https://example.com/catalog.json",url,&reason));
    assert(reason.find("github.com")!=std::string::npos);
    const char *bad[]={"https://raw.githubusercontent.com.evil/a/b/main/catalog.json",
        "https://raw.githubusercontent.com/a/b/main/../catalog.json",
        "https://raw.githubusercontent.com/a/b/main/catalog.json?token=secret",
        "https://raw.githubusercontent.com/a/b/main/%2e%2e/catalog.json",
        "https://raw.githubusercontent.com/a/b/main/a.xex",
        "https://raw.githubusercontent.com/a/b/catalog.json",
        "a/b/extra","a/b\nX","https://example.com/catalog.json","a/..","a b/c",""};
    for(size_t i=0;i<sizeof(bad)/sizeof(bad[0]);++i) assert(!NormalizeCommunitySource(bad[i],url));
    CommunityOffers offers;
    const char *good="{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[{\"id\":\"connectx\",\"version\":\"1.0.0\"},{\"id\":\"netiso\",\"version\":\"1.0.2\"},{\"id\":\"unknown\",\"version\":\"1.0.0\"}]}";
    assert(Parse(good,offers) && offers.count==2 && offers.skipped==1);
    assert(offers.match[PluginConnectX] && offers.match[PluginNetIso]);
    assert(strcmp(offers.version[PluginNetIso],"1.0.2")==0);
    assert(ParseError("{\"schemaVersion\":1,\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[]}","repeats"));
    assert(ParseError("{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"native\",\"plugins\":[]}","delivery"));
    assert(ParseError("{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[{\"id\":\"connectx\",\"version\":\"1.0.0\",\"url\":\"x\"}]}","download"));
    assert(ParseError("{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[{\"id\":\"netiso\",\"version\":\"1.0.0\"},{\"id\":\"netiso\",\"version\":\"1.0.0\"}]}","repeat"));
    assert(ParseError("{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[{\"id\":\"netiso\",\"version\":\"bad\"}]}","version"));
    assert(ParseError("{\"schemaVersion\":1,\"pluginSdkVersion\":9,\"delivery\":\"bundled\",\"plugins\":[]}","SDK"));
    assert(ParseError("{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[]} trailing","JSON"));
    assert(ParseError("{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[{\"id\":\"netiso\\u0000\",\"version\":\"1.0.0\"}]}","ASCII"));
    assert(ParseError("not json","JSON"));
    assert(ParseError("[]","top level"));
    std::string huge(CommunityCatalogMax+1,' '); assert(!ParseCommunityCatalog(huge.c_str(),huge.size(),offers));
    assert(ParseError("[[[[[[[[[[]]]]]]]]]]","nesting"));
    assert(!ParseCommunityCatalog("{}",3,offers));
    // A newer catalog version is offered as an update, not installed code.
    assert(Parse("{\"schemaVersion\":1,\"pluginSdkVersion\":2,\"delivery\":\"bundled\",\"plugins\":[{\"id\":\"connectx\",\"version\":\"9.9.9\"}]}",offers));
    assert(offers.match[PluginConnectX] && strcmp(offers.version[PluginConnectX],"9.9.9")==0);

    PluginState state;
    saved[0]=savedVersion[0]='\0';
    assert(!ApplyPluginAction(state,PluginConnectX,InstallCommunityPlugin,Write));
    assert(ApplyPluginAction(state,PluginConnectX,InstallCommunityPlugin,Write,true,"1.0.1"));
    assert(state.community[PluginConnectX] && state.installed[PluginConnectX] && !state.enabled[PluginConnectX]);
    assert(strcmp(state.version[PluginConnectX],"1.0.1")==0);
    assert(strcmp(saved,"community-off")==0);
    assert(strcmp(savedVersion,"1.0.1")==0);
    assert(!ApplyPluginAction(state,PluginConnectX,EnablePlugin,Write));
    assert(ApplyPluginAction(state,PluginConnectX,EnablePlugin,Write,true));
    assert(strcmp(saved,"community-on")==0);
    PluginState reload; LoadPluginSettings(reload,Read);
    assert(reload.community[PluginConnectX] && reload.enabled[PluginConnectX]);
    assert(strcmp(reload.version[PluginConnectX],"1.0.1")==0);
    assert(ApplyPluginAction(reload,PluginConnectX,UpdatePlugin,Write,true,"1.0.2"));
    assert(strcmp(reload.version[PluginConnectX],"1.0.2")==0);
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
        // The older published test catalog also lists the removed sample
        // plugins; they are skipped as unknown IDs.
        assert(offers.count==BuiltinPluginCount && offers.match[PluginConnectX] && offers.match[PluginNetIso]);
        puts("Published catalog offers both compiled providers");
    }
    puts("Community source/catalog parser and installation state passed");
    return 0;
}
