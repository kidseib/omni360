// SPDX-License-Identifier: AGPL-3.0-only
// Adapter for a user-provided, already mounted ConnectX SMB drive. This does
// not load/patch the proprietary XEX, guess exports or change DashLaunch.
#ifndef OMNI_PLUGIN_CONNECTX_LAUNCH_PROVIDER_H
#define OMNI_PLUGIN_CONNECTX_LAUNCH_PROVIDER_H
#include "../sdk/LaunchProvider.h"

namespace OmniPlugins
{
inline bool ClaimsConnectX(const Request &request)
{
    return IsConnectXPath(request.folder);
}

inline Decision PrepareConnectX(const Request &request, const Services &)
{
    if (!ClaimsConnectX(request))
        return Decide(NotHandled, 0);
    if (!IsConnectXGameFolder(request.folder))
        return Decide(BlockLaunch, "Invalid ConnectX game folder; select a folder with default.xex.");
    return Decide(LaunchDefaultXex, 0);
}

inline LaunchProvider ConnectXProvider()
{
    LaunchProvider p = { LaunchProviderVersion, sizeof(LaunchProvider),
        "connectx", PrepareConnectX, NetworkConnectX };
    return p;
}
}
#endif
