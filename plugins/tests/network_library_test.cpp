// SPDX-License-Identifier: AGPL-3.0-only
// Host tests for network library locations, the plain-words host detector,
// the extracted-game scanner and network/library merge expectations.
#include "../connectx/NetworkLibrary.h"
#include "../PluginRegistry.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using namespace OmniPlugins;

#ifndef GOD_CONTENT_GAMES_ON_DEMAND
#define GOD_CONTENT_GAMES_ON_DEMAND 0x00007000UL
#endif

static void MakeDir(const char *path)
{
    CreateDirectoryA(path, NULL);
    assert(GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES);
}

static void WriteText(const char *path, const char *text)
{
    FILE *f = NULL;
    assert(fopen_s(&f, path, "wb") == 0 && f != NULL);
    fwrite(text, 1, strlen(text), f);
    fclose(f);
}

static void DeleteTree(const char *root)
{
    char pattern[600];
    _snprintf(pattern, sizeof(pattern), "%s\\*", root);
    WIN32_FIND_DATAA data;
    HANDLE find = FindFirstFileA(pattern, &data);
    if (find != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (strcmp(data.cFileName, ".") == 0 || strcmp(data.cFileName, "..") == 0)
                continue;
            char child[600];
            _snprintf(child, sizeof(child), "%s\\%s", root, data.cFileName);
            if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                DeleteTree(child);
            else
                DeleteFileA(child);
        } while (FindNextFileA(find, &data));
        FindClose(find);
    }
    RemoveDirectoryA(root);
}

// Test metadata reader: accepts only a file that starts with XEX2, and gives
// each game a deterministic title/media ID from its folder name so search,
// detail and duplicate checks can use real scanner output.
static bool ReadMetadata(const char *folder, const char *exe, NetworkExtractedGame *out, void *context)
{
    int *reads = (int *)context;
    if (reads)
        ++*reads;
    FILE *f = NULL;
    if (fopen_s(&f, exe, "rb") != 0 || f == NULL)
        return false;
    char magic[4] = { 0, 0, 0, 0 };
    const size_t got = fread(magic, 1, 4, f);
    fclose(f);
    if (got != 4 || memcmp(magic, "XEX2", 4) != 0)
        return false;
    memset(out, 0, sizeof(*out));
    const char *name = strstr(folder, "GameA") ? "Game A" : strstr(folder, "GameB") ? "Game B" : "Unknown";
    strcpy(out->displayName, name);
    out->titleId = strstr(folder, "GameA") ? 0x4D5307E6UL : 0x41560817UL;
    out->mediaId = out->titleId ^ 0x11111111UL;
    out->contentType = GOD_CONTENT_GAMES_ON_DEMAND;
    out->discNumber = 1;
    out->discCount = 1;
    return true;
}

int main()
{
    // 1. Network location model: add, duplicate, persist round-trip, remove.
    assert(strcmp(NETWORK_LOCATION_KEY, "network-games-path: ") == 0);
    NetworkLocations list;
    assert(list.count == 0);
    char normal[NetworkLocationKeyCapacity];
    assert(NormaliseNetworkLocation("  conx:/Games/  ", normal, sizeof(normal)));
    assert(strcmp(normal, "ConX:\\Games") == 0);
    assert(NormaliseNetworkLocation("conx:\\games", normal, sizeof(normal)));
    assert(strcmp(normal, "ConX:\\games") == 0);
    assert(NormaliseNetworkLocation("ConX:\\", normal, sizeof(normal)));
    assert(strcmp(normal, "ConX:") == 0);
    assert(NormaliseNetworkLocation("  connx:/Games/  ", normal, sizeof(normal)));
    assert(strcmp(normal, "ConnX:\\Games") == 0);
    assert(NormaliseNetworkLocation("ConnX:\\", normal, sizeof(normal)));
    assert(strcmp(normal, "ConnX:") == 0);
    char exe[600];
    assert(NetworkGameExecutable("ConnX:\\Games\\GameA", exe, sizeof(exe)));
    assert(strcmp(exe, "ConnX:\\Games\\GameA\\default.xex") == 0);
    assert(!NormaliseNetworkLocation("Hdd1:\\Games", normal, sizeof(normal)));
    assert(!NormaliseNetworkLocation("ConX:\\Games\\..\\Bad", normal, sizeof(normal)));
    assert(!NormaliseNetworkLocation("ConnX:\\Games\\..\\Bad", normal, sizeof(normal)));
    assert(AddNetworkLocation(list, "conx:", 3));
    assert(AddNetworkLocation(list, "ConX:\\Games", 2));
    assert(!AddNetworkLocation(list, "ConX:\\Games", 3)); // duplicate
    assert(list.count == 2);
    assert(FindNetworkLocation(list, "ConX:"));
    assert(FindNetworkLocation(list, "conx:\\GAMES"));

    // Persist as clear network-flag settings lines, parse back, then remove.
    char line[NetworkLocationKeyCapacity + 32];
    char value[NetworkLocationKeyCapacity + 16];
    FormatNetworkLocationValue(list.items[1].path, list.items[1].depth, value, sizeof(value));
    _snprintf(line, sizeof(line), "%s%s", NETWORK_LOCATION_KEY, value);
    assert(strcmp(line, "network-games-path: ConX:\\Games|2") == 0);
    NetworkLocation parsed;
    assert(ParseNetworkLocationValue(line, &parsed));
    assert(strcmp(parsed.path, "ConX:\\Games") == 0 && parsed.depth == 2);
    NetworkLocations reloaded;
    for (int i = 0; i < list.count; ++i)
    {
        FormatNetworkLocationValue(list.items[i].path, list.items[i].depth, value, sizeof(value));
        _snprintf(line, sizeof(line), "%s%s", NETWORK_LOCATION_KEY, value);
        assert(ParseNetworkLocationValue(line, &parsed));
        assert(AddNetworkLocation(reloaded, parsed.path, parsed.depth));
    }
    assert(reloaded.count == 2);
    assert(strcmp(reloaded.items[0].path, "ConX:") == 0);
    assert(strcmp(reloaded.items[1].path, "ConX:\\Games") == 0 && reloaded.items[1].depth == 2);
    assert(RemoveNetworkLocation(reloaded, 0));
    assert(reloaded.count == 1 && strcmp(reloaded.items[0].path, "ConX:\\Games") == 0);
    assert(!RemoveNetworkLocation(reloaded, 5));

    // 2. Availability and plain-words detector.
    assert(EvaluateNetworkLocation("ConX:\\Games", false, false) == NetworkLocationNoHost);
    assert(strcmp(NetworkLocationReason(NetworkLocationNoHost),
                  "no ConX: or ConnX: drive: OmniConnectXHost.xex (at boot) or a ConnectX host (Aurora/FSD plugin) must be running") == 0);
    assert(EvaluateNetworkLocation("ConX:\\Games", true, false) == NetworkLocationShareNotConnected);
    assert(strcmp(NetworkLocationReason(NetworkLocationShareNotConnected), "share not connected") == 0);
    assert(EvaluateNetworkLocation("ConX:\\Games", true, true) == NetworkLocationAvailable);
    assert(strcmp(NetworkLocationReason(NetworkLocationAvailable), "") == 0);
    assert(EvaluateNetworkLocation("Hdd1:\\Games", true, true) == NetworkLocationInvalid);

    // 3. Extracted-game scanner: valid game, nested game, several games,
    // missing default.xex, half-copied (bad/empty default.xex), unreadable
    // root, and rescans when a game is added or removed.
    char temp[MAX_PATH];
    const DWORD tempLen = GetTempPathA(sizeof(temp), temp);
    assert(tempLen > 0 && tempLen < sizeof(temp));
    char root[MAX_PATH];
    _snprintf(root, sizeof(root), "%somni360-netlib-test", temp);
    DeleteTree(root);
    MakeDir(root);
    char dir[MAX_PATH];
    _snprintf(dir, sizeof(dir), "%s\\GameA", root); MakeDir(dir);
    _snprintf(dir, sizeof(dir), "%s\\GameA\\default.xex", root); WriteText(dir, "XEX2AAAA");
    _snprintf(dir, sizeof(dir), "%s\\Nested", root); MakeDir(dir);
    _snprintf(dir, sizeof(dir), "%s\\Nested\\More", root); MakeDir(dir);
    _snprintf(dir, sizeof(dir), "%s\\Nested\\More\\GameB", root); MakeDir(dir);
    _snprintf(dir, sizeof(dir), "%s\\Nested\\More\\GameB\\default.xex", root); WriteText(dir, "XEX2BBBB");
    _snprintf(dir, sizeof(dir), "%s\\NoExe", root); MakeDir(dir);
    _snprintf(dir, sizeof(dir), "%s\\NoExe\\readme.txt", root); WriteText(dir, "not a game");
    _snprintf(dir, sizeof(dir), "%s\\HalfCopied", root); MakeDir(dir);
    _snprintf(dir, sizeof(dir), "%s\\HalfCopied\\default.xex", root); WriteText(dir, "");
    _snprintf(dir, sizeof(dir), "%s\\NotXex", root); MakeDir(dir);
    _snprintf(dir, sizeof(dir), "%s\\NotXex\\default.xex", root); WriteText(dir, "NOPE");

    NetworkExtractedGame games[8];
    int unreadable = 0, reads = 0;
    int count = ScanNetworkExtractedGames(root, 3, games, 8, ReadMetadata, &reads, &unreadable);
    assert(count == 2);
    assert(unreadable == 2);
    assert(reads == 4); // both good games, half-copied and wrong-header were read and rejected
    bool sawA = false, sawB = false;
    for (int i = 0; i < count; ++i)
    {
        if (strcmp(games[i].displayName, "Game A") == 0)
        {
            assert(strstr(games[i].folder, "\\GameA") != NULL);
            assert(games[i].titleId == 0x4D5307E6UL);
            assert(games[i].mediaId != 0);
            assert(games[i].discNumber == 1 && games[i].discCount == 1);
            sawA = true;
        }
        if (strcmp(games[i].displayName, "Game B") == 0)
        {
            assert(strstr(games[i].folder, "\\Nested\\More\\GameB") != NULL);
            sawB = true;
        }
    }
    assert(sawA && sawB);
    // No default.xex directory produced no entry, and no half-copied entry.
    for (int i = 0; i < count; ++i)
    {
        assert(strstr(games[i].folder, "NoExe") == NULL);
        assert(strstr(games[i].folder, "HalfCopied") == NULL);
        assert(strstr(games[i].folder, "NotXex") == NULL);
    }
    // Rescan after removing GameA sees only GameB.
    _snprintf(dir, sizeof(dir), "%s\\GameA\\default.xex", root);
    DeleteFileA(dir);
    _snprintf(dir, sizeof(dir), "%s\\GameA", root);
    RemoveDirectoryA(dir);
    count = ScanNetworkExtractedGames(root, 3, games, 8, ReadMetadata, &reads, &unreadable);
    assert(count == 1 && strcmp(games[0].displayName, "Game B") == 0);
    // Missing/unreadable root yields no entries.
    char missing[MAX_PATH];
    _snprintf(missing, sizeof(missing), "%s\\NoSuchRoot", root);
    count = ScanNetworkExtractedGames(missing, 3, games, 8, ReadMetadata, &reads, &unreadable);
    assert(count == 0 && unreadable == 1);

    // 4. Library merge expectations: network entry beside a local one, the
    // network tag, search, detail data and launch path.
    char netFolder[512];
    // The scanner's metadata is recorded under the ConX: location it came from.
    strcpy(netFolder, "ConX:\\Games\\GameB");
    NetworkExtractedGame merged[4];
    int mergedCount = 0;
    // Local copy first, then network copy with the same title/media/disc.
    strcpy(merged[mergedCount].folder, "Hdd1:\\Games\\GameB");
    strcpy(merged[mergedCount].displayName, "Game B");
    merged[mergedCount].titleId = 0x41560817UL;
    merged[mergedCount].mediaId = 0x41560817UL ^ 0x11111111UL;
    merged[mergedCount].contentType = GOD_CONTENT_GAMES_ON_DEMAND;
    merged[mergedCount].discNumber = 1;
    merged[mergedCount].discCount = 1;
    mergedCount++;
    merged[mergedCount] = games[0];
    strcpy(merged[mergedCount].folder, netFolder);
    mergedCount++;

    // Provider/registry view: the network entry is claimed by ConnectX and
    // carries the visible ConnectX tag; the local entry is not.
    const PluginDescriptor *descriptors = BuiltInPlugins();
    unsigned identity = NetworkNone;
    const char *networkName = NULL;
    Request netRequest = { merged[1].folder };
    Request localRequest = { merged[0].folder };
    assert(NetworkIdentityForFolder(netRequest, descriptors, BuiltinPluginCount, &identity, &networkName));
    assert(identity == NetworkConnectX && strcmp(networkName, "ConnectX") == 0);
    assert(!NetworkIdentityForFolder(localRequest, descriptors, BuiltinPluginCount, &identity, NULL));
    // Merge rule: local wins for the same release, whichever order.
    CopySlot localSlot = { 0x41560817UL, merged[0].mediaId, 1, false };
    CopySlot netSlot = { 0x41560817UL, merged[1].mediaId, 1, true };
    assert(PreferLocalNetworkCopy(localSlot, netSlot) == CopyKeepListed);
    assert(PreferLocalNetworkCopy(netSlot, localSlot) == CopyReplaceListedWithCandidate);
    // Search finds both entries by name, case-insensitively.
    assert(NetworkNameMatchesQuery(merged[1].displayName, "game b"));
    assert(NetworkNameMatchesQuery(merged[0].displayName, "GAME"));
    assert(!NetworkNameMatchesQuery(merged[1].displayName, "zelda"));
    // Detail data keeps the scanner's title/media/disc metadata and folder.
    assert(merged[1].titleId == 0x41560817UL);
    assert(merged[1].mediaId != 0 && merged[1].discNumber == 1 && merged[1].discCount == 1);
    assert(strcmp(merged[1].folder, netFolder) == 0);
    // Launch path: the game's default.xex with its folder preserved.
    char launchExe[600], expectedExe[620];
    _snprintf(expectedExe, sizeof(expectedExe), "%s\\default.xex", netFolder);
    assert(NetworkGameExecutable(merged[1].folder, launchExe, sizeof(launchExe)));
    assert(strcmp(launchExe, expectedExe) == 0);
    assert(!NetworkGameExecutable("Hdd1:\\Games\\GameB", launchExe, sizeof(launchExe)));

    DeleteTree(root);
    printf("network_library_test: PASS\n");
    return 0;
}
