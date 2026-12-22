// SPDX-License-Identifier: AGPL-3.0-only
// Compile-time registry: add a provider here, keeping dashboard launch code
// unchanged. External binary loading is deliberately not part of SDK v1.
#ifndef OMNI_PLUGIN_REGISTRY_H
#define OMNI_PLUGIN_REGISTRY_H
#include "sdk/LaunchProvider.h"
#include "netiso/NetIsoLaunchProvider.h"

namespace OmniPlugins
{
inline LaunchPlan ResolveBuiltInLaunch(const Request &request, const Services &services)
{
    const LaunchProvider providers[] = { NetIsoProvider() };
    return ResolveLaunch(request, services, providers,
                         sizeof(providers) / sizeof(providers[0]));
}
}
#endif
