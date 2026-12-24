// SPDX-License-Identifier: AGPL-3.0-only
#ifndef OMNI_COMMUNITY_CATALOG_H
#define OMNI_COMMUNITY_CATALOG_H
#include "../PluginRegistry.h"
#include "../../src/cJSON.h"
#include <string>

namespace OmniPlugins
{
enum { CommunitySourceCount = 3, CommunityUrlCapacity = 240, CommunityCatalogMax = 16384 };

// Only public raw GitHub HTTPS catalog URLs. No redirects, arbitrary hosts,
// query parameters, userinfo, percent encoding, or traversal.
inline bool CatalogSegment(const std::string &s)
{
    if (s.empty() || s == "." || s == "..") return false;
    for (size_t i=0;i<s.size();++i)
    {
        const char c=s[i];
        if (!((c>='a' && c<='z') || (c>='A' && c<='Z') ||
              (c>='0' && c<='9') || c=='-' || c=='_' || c=='.')) return false;
    }
    return true;
}

inline bool NormalizeCommunitySource(const char *text, std::string &out)
{
    out.clear();
    if (!text || !*text || strlen(text)>=CommunityUrlCapacity) return false;
    const std::string raw="https://raw.githubusercontent.com/";
    const std::string github="https://github.com/";
    std::string path=text;
    // Short console-keyboard alias for the public community test catalog.
    // Save the canonical raw URL; no redirects or generic backslashes.
    if (path == "kidseib/o360p" || path == "kidseib\\o360p")
        path = "kidseib/omni360-community-plugins";
    bool full=path.compare(0,raw.size(),raw)==0;
    if (full) path.erase(0,raw.size());
    else if (path.compare(0,github.size(),github)==0) path.erase(0,github.size());
    if (!full)
    {
        size_t slash=path.find('/');
        if(slash==std::string::npos || path.find('/',slash+1)!=std::string::npos ||
           !CatalogSegment(path.substr(0,slash)) || !CatalogSegment(path.substr(slash+1))) return false;
        path+="/main/catalog.json";
    }
    size_t start=0, count=0;
    for (;;)
    {
        size_t slash=path.find('/',start);
        const std::string part=path.substr(start,slash==std::string::npos ? slash : slash-start);
        if (!CatalogSegment(part)) return false;
        ++count;
        if (slash==std::string::npos) break;
        start=slash+1;
    }
    if (count<4 || path.size()<5 || path.substr(path.size()-5)!=".json" ||
        raw.size()+path.size()>=CommunityUrlCapacity) return false;
    out=raw+path;
    return true;
}

struct CommunityOffers
{
    bool match[BuiltinPluginCount];
    int count, skipped;
    CommunityOffers() : count(0), skipped(0) { memset(match,0,sizeof(match)); }
};

// Restrict nesting before the JSON library allocates or recurses. ASCII only,
// no escapes or embedded NUL, bounded by response size; catalog metadata is
// not displayed or executed. Unknown/incompatible entries are skipped.
inline bool CatalogShape(const char *data, size_t size)
{
    if (!data || !size || size>CommunityCatalogMax) return false;
    int depth=0; bool quoted=false;
    for(size_t i=0;i<size;++i)
    {
        unsigned char c=(unsigned char)data[i];
        if(c==0 || c>=128 || c=='\\' || (c<32 && c!='\r' && c!='\n' && c!='\t')) return false;
        if(c=='"') quoted=!quoted;
        else if(!quoted && (c=='{' || c=='[')) { if(++depth>8) return false; }
        else if(!quoted && (c=='}' || c==']')) { if(--depth<0) return false; }
    }
    return !quoted && depth==0;
}
inline const cJSON *UniqueField(const cJSON *obj,const char *key)
{
    const cJSON *found=0;
    if(!cJSON_IsObject(obj)) return 0;
    for(const cJSON *it=obj->child;it;it=it->next)
        if(it->string && strcmp(it->string,key)==0)
        {
            if(found) return 0;
            found=it;
        }
    return found;
}
inline bool ExactString(const cJSON *v, const char *s)
{
    return cJSON_IsString(v) && v->valuestring && strcmp(v->valuestring,s)==0;
}
inline bool ExactNumber(const cJSON *v,int n)
{
    return cJSON_IsNumber(v) && v->valuedouble==n;
}
// No external code or file paths are accepted. Remote entries are offers
// to register a matching already compiled implementation. A mismatched
// version cannot replace a local provider.
inline bool ParseCommunityCatalog(const char *data,size_t size,CommunityOffers &out)
{
    out=CommunityOffers();
    if(!CatalogShape(data,size)) return false;
    std::string copy(data,size);
    cJSON *root=cJSON_ParseWithOpts(copy.c_str(),NULL,1);
    if(!root) return false;
    const cJSON *entries=UniqueField(root,"plugins");
    bool ok=ExactNumber(UniqueField(root,"schemaVersion"),1) &&
        ExactNumber(UniqueField(root,"pluginSdkVersion"),PluginSdkVersion) &&
        ExactString(UniqueField(root,"delivery"),"bundled") &&
        cJSON_IsArray(entries) && cJSON_GetArraySize(entries)<=32;
    if(ok)
    {
        for(const cJSON *it=entries->child;it;it=it->next)
        {
            const cJSON *id=UniqueField(it,"id"), *v=UniqueField(it,"version");
            int found=-1;
            for(int k=0;k<BuiltinPluginCount;++k)
                if(ValidPluginIndex(k) && ExactString(id,BundledPluginCatalog()[k].id) &&
                   ExactString(v,BundledPluginCatalog()[k].version)) { found=k; break; }
            if(found<0) { ++out.skipped; continue; }
            // Duplicates and executable/download fields are not valid offers.
            if(out.match[found] || cJSON_GetObjectItemCaseSensitive(it,"url") ||
               cJSON_GetObjectItemCaseSensitive(it,"download") || cJSON_GetObjectItemCaseSensitive(it,"xex") ||
               cJSON_GetObjectItemCaseSensitive(it,"path"))
            { ok=false; break; }
            out.match[found]=true; ++out.count;
        }
    }
    cJSON_Delete(root);
    if(!ok) out=CommunityOffers();
    return ok;
}
}
#endif
