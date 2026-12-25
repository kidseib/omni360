// SPDX-License-Identifier: AGPL-3.0-only
// Community catalog client. The core Omni360 dashboard compiles no plugins:
// a catalog source lists source plugins (id, version, optional name) and
// installing one records it in settings.txt. No source-supplied path, URL or
// executable is accepted here.
#ifndef OMNI_COMMUNITY_CATALOG_H
#define OMNI_COMMUNITY_CATALOG_H
#include "../PluginRegistry.h"
#include "../../src/cJSON.h"
#include <string>
#include <algorithm>
#include <stdlib.h>

namespace OmniPlugins
{
enum
{
    CommunitySourceCount = 3,
    CommunityUrlCapacity = 240,
    CommunityCatalogMax = 16384,
    CommunityOfferMax = 16,
    CommunityOfferNameCapacity = 64
};

struct CommunityOffer
{
    char id[PluginIdCapacity];
    char version[PluginVersionCapacity];
    char name[CommunityOfferNameCapacity];
};

struct CommunityOffers
{
    int count;
    int skipped;
    CommunityOffer items[CommunityOfferMax];
    CommunityOffers() : count(0), skipped(0)
    {
        memset(items, 0, sizeof(items));
    }
};

inline int FindOffer(const CommunityOffers &offers, const char *id)
{
    if (!id) return -1;
    for (int i = 0; i < offers.count; ++i)
        if (strcmp(offers.items[i].id, id) == 0) return i;
    return -1;
}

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

inline bool CommunityFail(std::string *reason, const char *message)
{
    if (reason) *reason = message;
    return false;
}

inline bool EqualsNoCase(const std::string &a, const char *b)
{
    const size_t n = strlen(b);
    if (a.size() != n) return false;
    for (size_t i = 0; i < n; ++i)
    {
        char x = a[i], y = b[i];
        if (x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z') y = (char)(y - 'A' + 'a');
        if (x != y) return false;
    }
    return true;
}

inline bool EndsWithJson(const std::string &s)
{
    return s.size() >= 5 && s.compare(s.size() - 5, 5, ".json") == 0;
}

inline bool StartsWithText(const std::string &s, const char *prefix)
{
    const size_t n = strlen(prefix);
    return s.size() >= n && s.compare(0, n, prefix) == 0;
}

// Accepts:
//   owner/repository                        -> raw main/catalog.json
//   owner/repository/branch/path.json       -> raw path
//   github.com/owner/repository[/tree/branch | /blob/branch/path.json]
//   raw.githubusercontent.com/owner/repository/branch/path.json
//   kidseib/o360p (short alias for the community test catalog)
// Backslashes from the console keyboard are treated as separators. Anything
// else is rejected with a plain reason in *reason.
inline bool NormalizeCommunitySource(const char *text, std::string &out, std::string *reason)
{
    out.clear();
    if (reason) reason->clear();
    if (!text || !*text) return CommunityFail(reason, "Enter a GitHub repository or catalog link.");
    std::string path;
    for (const char *p = text; *p; ++p)
        path += *p == '\\' ? '/' : *p;
    while (!path.empty() && (path[0] == ' ' || path[0] == '\t' || path[0] == '\r' || path[0] == '\n'))
        path.erase(0, 1);
    while (!path.empty() && (path[path.size() - 1] == ' ' || path[path.size() - 1] == '\t' ||
                             path[path.size() - 1] == '\r' || path[path.size() - 1] == '\n'))
        path.erase(path.size() - 1);
    for (size_t i = 0; i < path.size(); ++i)
        if (path[i] == ' ' || path[i] == '\t' || path[i] == '\r' || path[i] == '\n')
            return CommunityFail(reason, "Remove spaces from the source link.");
    while (path.size() > 1 && path[path.size() - 1] == '/')
        path.erase(path.size() - 1);
    if (path.empty() || path.size() >= CommunityUrlCapacity)
        return CommunityFail(reason, "Source link is empty or too long.");
    if (path.find('?') != std::string::npos || path.find('#') != std::string::npos)
        return CommunityFail(reason, "Remove query strings or fragments from the link.");
    if (path.find('%') != std::string::npos)
        return CommunityFail(reason, "Encoded characters are not allowed in the link.");
    if (EqualsNoCase(path, "kidseib/o360p"))
        path = "kidseib/omni360-community-plugins";

    const std::string raw = "https://raw.githubusercontent.com/";
    const std::string github = "https://github.com/";
    bool explicitHttps = false, full = false, githubLink = false;
    if (StartsWithText(path, "http://"))
        return CommunityFail(reason, "Use https://, not http://.");
    if (StartsWithText(path, "https://"))
    {
        explicitHttps = true;
        if (StartsWithText(path, raw.c_str()))
        {
            path.erase(0, raw.size());
            full = true;
        }
        else if (StartsWithText(path, github.c_str()))
        {
            path.erase(0, github.size());
            githubLink = true;
        }
        else
            return CommunityFail(reason, "Only github.com repository links and raw.githubusercontent.com catalog links are allowed.");
    }
    else if (StartsWithText(path, "raw.githubusercontent.com/"))
    {
        path.erase(0, strlen("raw.githubusercontent.com/"));
        full = true;
    }
    else if (StartsWithText(path, "github.com/"))
    {
        path.erase(0, strlen("github.com/"));
        githubLink = true;
    }
    else if (path.find(':') != std::string::npos)
        return CommunityFail(reason, "Only public GitHub https links are allowed.");

    if (full || githubLink)
    {
        // Split owner/repository from the rest of a GitHub link.
        size_t first = path.find('/');
        if (first == std::string::npos)
            return CommunityFail(reason, "The link needs owner and repository, e.g. kidseib/omni360-community-plugins.");
        size_t second = path.find('/', first + 1);
        const std::string owner = path.substr(0, first);
        const std::string repo = path.substr(first + 1,
            second == std::string::npos ? std::string::npos : second - first - 1);
        if (!CatalogSegment(owner) || !CatalogSegment(repo))
            return CommunityFail(reason, "The link needs a valid GitHub owner and repository.");
        if (second == std::string::npos)
        {
            if (full)
                return CommunityFail(reason, "A raw catalog link needs owner, repository, branch and file, e.g. owner/repository/main/catalog.json.");
            path = owner + "/" + repo + "/main/catalog.json";
        }
        else
        {
            const std::string rest = path.substr(second + 1);
            if (githubLink)
            {
                if (StartsWithText(rest, "tree/"))
                {
                    const std::string branch = rest.substr(5);
                    if (branch.empty() || branch.find('/') != std::string::npos || !CatalogSegment(branch))
                        return CommunityFail(reason, "A GitHub tree link should name one branch: github.com/owner/repository/tree/branch.");
                    path = owner + "/" + repo + "/" + branch + "/catalog.json";
                }
                else if (StartsWithText(rest, "blob/"))
                {
                    path = owner + "/" + repo + "/" + rest.substr(5);
                }
                else
                    return CommunityFail(reason, "Use github.com/owner/repository or a /blob/branch/catalog.json link.");
            }
            else
                path = owner + "/" + repo + "/" + rest;
        }
    }
    else
    {
        // Shorthand typed on the console keyboard.
        const size_t slashes = (size_t)std::count(path.begin(), path.end(), '/');
        if (slashes == 0)
            return CommunityFail(reason, "Enter owner/repository, e.g. kidseib/omni360-community-plugins or kidseib/o360p.");
        if (slashes == 1 && EndsWithJson(path))
            return CommunityFail(reason, "This is a user/file path, not owner/repository. Enter owner/repository, e.g. kidseib/omni360-community-plugins.");
        if (slashes == 1)
            path += "/main/catalog.json";
        else if (slashes == 2)
            return CommunityFail(reason, "A catalog link needs owner, repository, branch and file, e.g. owner/repository/main/catalog.json.");
    }

    size_t start = 0, count = 0;
    for (;;)
    {
        size_t slash = path.find('/', start);
        const std::string part = path.substr(start, slash == std::string::npos ? slash : slash - start);
        if (!CatalogSegment(part))
            return CommunityFail(reason, "The source link contains an invalid path component.");
        ++count;
        if (slash == std::string::npos) break;
        start = slash + 1;
    }
    if (count < 4)
        return CommunityFail(reason, "A catalog link needs owner, repository, branch and file, e.g. owner/repository/main/catalog.json.");
    if (!EndsWithJson(path))
        return CommunityFail(reason, "The catalog link must point to a .json file.");
    if (raw.size() + path.size() >= CommunityUrlCapacity)
        return CommunityFail(reason, "The source link is too long.");
    out = raw + path;
    return true;
}

inline bool NormalizeCommunitySource(const char *text, std::string &out)
{
    return NormalizeCommunitySource(text, out, 0);
}

inline bool ValidCatalogVersion(const cJSON *v, char *out, size_t capacity)
{
    if (!cJSON_IsString(v) || !v->valuestring || !capacity) return false;
    const char *s = v->valuestring;
    const size_t n = strlen(s);
    if (n < 5 || n >= capacity || n > 15) return false;
    int parts = 1, digits = 0;
    for (size_t i = 0; i < n; ++i)
    {
        const char c = s[i];
        if (c >= '0' && c <= '9')
        {
            if (++digits > 3) return false;
        }
        else if (c == '.')
        {
            if (digits == 0 || ++parts > 3) return false;
            digits = 0;
        }
        else
            return false;
    }
    if (digits == 0 || parts != 3) return false;
    memcpy(out, s, n + 1);
    return true;
}

inline int ComparePluginVersions(const char *a, const char *b)
{
    // Both are validated digits.digits.digits.
    const char *pa = a, *pb = b;
    for (int part = 0; part < 3; ++part)
    {
        long x = 0, y = 0;
        while (*pa >= '0' && *pa <= '9') x = x * 10 + (*pa++ - '0');
        while (*pb >= '0' && *pb <= '9') y = y * 10 + (*pb++ - '0');
        if (x != y) return x < y ? -1 : 1;
        if (*pa == '.') ++pa;
        if (*pb == '.') ++pb;
    }
    return 0;
}

// Restrict nesting before the JSON library allocates or recurses. ASCII only,
// no escapes or embedded NUL, bounded by response size; catalog metadata is
// not displayed or executed.
inline bool CatalogShapeDetailed(const char *data, size_t size, std::string *reason)
{
    if (!data || !size) return CommunityFail(reason, "Catalog response is empty.");
    if (size > CommunityCatalogMax) return CommunityFail(reason, "Catalog is larger than 16 KiB.");
    int depth = 0; bool quoted = false;
    for (size_t i = 0; i < size; ++i)
    {
        const unsigned char c = (unsigned char)data[i];
        if (c == 0 || c >= 128 || c == '\\' || (c < 32 && c != '\r' && c != '\n' && c != '\t'))
            return CommunityFail(reason, "Catalog must be plain ASCII without escapes or control characters.");
        if (c == '"') quoted = !quoted;
        else if (!quoted && (c == '{' || c == '[')) { if (++depth > 8) return CommunityFail(reason, "Catalog nesting is too deep."); }
        else if (!quoted && (c == '}' || c == ']')) { if (--depth < 0) return CommunityFail(reason, "Catalog brackets are not balanced."); }
    }
    if (quoted) return CommunityFail(reason, "Catalog has an unterminated string.");
    if (depth != 0) return CommunityFail(reason, "Catalog brackets are not balanced.");
    return true;
}

inline const cJSON *UniqueField(const cJSON *obj, const char *key)
{
    const cJSON *found = 0;
    if (!cJSON_IsObject(obj)) return 0;
    for (const cJSON *it = obj->child; it; it = it->next)
        if (it->string && strcmp(it->string, key) == 0)
        {
            if (found) return 0;
            found = it;
        }
    return found;
}
inline bool ExactString(const cJSON *v, const char *s)
{
    return cJSON_IsString(v) && v->valuestring && strcmp(v->valuestring, s) == 0;
}
inline bool ExactNumber(const cJSON *v, int n)
{
    return cJSON_IsNumber(v) && v->valuedouble == n;
}
inline const cJSON *RepeatedField(const cJSON *obj, const char *key)
{
    int count = 0;
    if (!cJSON_IsObject(obj)) return 0;
    for (const cJSON *it = obj->child; it; it = it->next)
        if (it->string && strcmp(it->string, key) == 0 && ++count > 1)
            return it;
    return 0;
}

// Source-plugin catalog: schema v1, SDK v2, delivery "source". Entries name a
// plugin id, version and optional display name. No URLs, file paths or
// download fields are accepted.
inline bool ParseCommunityCatalogDetailed(const char *data, size_t size, CommunityOffers &out, std::string *reason)
{
    out = CommunityOffers();
    if (reason) reason->clear();
    if (!CatalogShapeDetailed(data, size, reason)) return false;
    std::string copy(data, size);
    cJSON *root = cJSON_ParseWithOpts(copy.c_str(), NULL, 1);
    if (!root)
        return CommunityFail(reason, "Catalog is not valid JSON.");
    if (!cJSON_IsObject(root))
    {
        cJSON_Delete(root);
        return CommunityFail(reason, "Catalog top level must be a JSON object.");
    }
    const cJSON *entries = UniqueField(root, "plugins");
    bool ok = true;
    if (RepeatedField(root, "schemaVersion") || RepeatedField(root, "pluginSdkVersion") ||
        RepeatedField(root, "delivery") || RepeatedField(root, "plugins"))
        ok = CommunityFail(reason, "Catalog repeats a top-level field.");
    else if (!ExactNumber(UniqueField(root, "schemaVersion"), 1))
        ok = CommunityFail(reason, "Unsupported catalog schemaVersion (expected 1).");
    else if (!ExactNumber(UniqueField(root, "pluginSdkVersion"), PluginSdkVersion))
        ok = CommunityFail(reason, "Catalog requires a different plugin SDK version.");
    else if (!ExactString(UniqueField(root, "delivery"), "source"))
        ok = CommunityFail(reason, "Catalog delivery must be \"source\".");
    else if (!cJSON_IsArray(entries) || cJSON_GetArraySize(entries) > CommunityOfferMax)
        ok = CommunityFail(reason, "Catalog plugins list is missing or too long.");
    if (ok)
    {
        for (const cJSON *it = entries->child; it; it = it->next)
        {
            const cJSON *id = UniqueField(it, "id"), *v = UniqueField(it, "version");
            const cJSON *name = UniqueField(it, "name");
            if (!cJSON_IsObject(it) || !cJSON_IsString(id) || !id->valuestring)
            {
                ok = CommunityFail(reason, "Catalog has an entry without a plugin id.");
                break;
            }
            if (!ValidPluginId(id->valuestring))
            {
                ++out.skipped;
                continue;
            }
            char version[PluginVersionCapacity];
            if (!ValidCatalogVersion(v, version, sizeof(version)))
            {
                ok = CommunityFail(reason, "Catalog entry has an invalid version (expected digits.digits.digits).");
                break;
            }
            // Duplicates and executable/download fields are not valid offers.
            const bool duplicate = FindOffer(out, id->valuestring) >= 0;
            if (duplicate || cJSON_GetObjectItemCaseSensitive(it, "url") ||
                cJSON_GetObjectItemCaseSensitive(it, "download") || cJSON_GetObjectItemCaseSensitive(it, "xex") ||
                cJSON_GetObjectItemCaseSensitive(it, "path") || cJSON_GetObjectItemCaseSensitive(it, "files"))
            {
                ok = CommunityFail(reason, "Catalog entries cannot repeat a plugin or include file/download fields.");
                break;
            }
            if (out.count >= CommunityOfferMax)
            {
                ok = CommunityFail(reason, "Catalog plugins list is missing or too long.");
                break;
            }
            CommunityOffer &offer = out.items[out.count];
            strcpy(offer.id, id->valuestring);
            strcpy(offer.version, version);
            if (cJSON_IsString(name) && name->valuestring && *name->valuestring &&
                strlen(name->valuestring) < sizeof(offer.name))
                strcpy(offer.name, name->valuestring);
            else
                strcpy(offer.name, offer.id);
            ++out.count;
        }
    }
    cJSON_Delete(root);
    if (!ok) out = CommunityOffers();
    return ok;
}

inline bool ParseCommunityCatalog(const char *data, size_t size, CommunityOffers &out)
{
    return ParseCommunityCatalogDetailed(data, size, out, 0);
}
}
#endif
