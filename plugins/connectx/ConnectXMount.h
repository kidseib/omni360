// SPDX-License-Identifier: AGPL-3.0-only
// MARKED SEAM: native ConnectX SMB mount.
//
// ConnectX currently mounts the share as ConX: outside Omni360. Omni360 only
// reads that folder. The default folder is ConX: or ConX:\Games.
//
// Do not add XDK calls, export ordinals, module loads or kernel patches here
// until the XDK agent answers docs/dev/XDK-QUESTIONS.md. When a verified
// interface exists, implement it inside ConnectXConnect() and
// ConnectXDisconnect() only; the settings UI and tests already call these
// two functions. Nothing here may write NAND, launch.ini or driver files.
#ifndef OMNI_PLUGIN_CONNECTX_MOUNT_H
#define OMNI_PLUGIN_CONNECTX_MOUNT_H
#include "ConnectXConfig.h"
#include <stdio.h>

namespace OmniPlugins
{
// Raised to 1 only after a verified native implementation lands and is
// tested on a real Xbox 360.
#define OMNI_CONNECTX_NATIVE_MOUNT_VERIFIED 0

enum ConnectXMountResult
{
    ConnectXMountUnavailable = 0,
    ConnectXMountOk,
    ConnectXMountInvalidConfig,
    ConnectXMountFailed
};

struct ConnectXMountReport
{
    ConnectXMountResult result;
    char message[224];
};

inline ConnectXMountReport ConnectXReport(ConnectXMountResult result, const char *message)
{
    ConnectXMountReport report;
    report.result = result;
    _snprintf(report.message, sizeof(report.message), "%s", message ? message : "");
    report.message[sizeof(report.message) - 1] = '\0';
    return report;
}

// The single native seam for connecting. The password is read here only;
// callers must never log it or write it to settings.txt.
inline ConnectXMountReport ConnectXConnect(const ConnectXConfig &config, const char *password)
{
    char reason[160];
    if (!ConnectXConfigValid(config, password, reason, sizeof(reason)))
        return ConnectXReport(ConnectXMountInvalidConfig, reason);
#if OMNI_CONNECTX_NATIVE_MOUNT_VERIFIED
#error "Implement the verified ConnectX native mount here before enabling it."
#else
    return ConnectXReport(ConnectXMountUnavailable,
        "Native ConnectX mount is not implemented in this build. Mount the share with compatible ConnectX as ConX: and use the existing mount.");
#endif
}

// The single native seam for disconnecting a mount that Omni360 started.
// An existing mount owned by another app is never torn down.
inline ConnectXMountReport ConnectXDisconnect(const ConnectXConfig &config)
{
    (void)config;
    return ConnectXReport(ConnectXMountUnavailable,
        "Omni360 did not start a ConnectX mount. Manage the existing ConX: share with ConnectX.");
}
}
#endif
