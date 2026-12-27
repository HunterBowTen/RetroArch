/* RetroRSX: a core's default controls (remap file), given once
 * SPDX-License-Identifier: GPL-3.0-or-later */

#ifndef RETRORSX_DEFAULT_REMAP_H
#define RETRORSX_DEFAULT_REMAP_H

#include <retro_common_api.h>

RETRO_BEGIN_DECLS

/* Before a core's remap files are looked for. RetroRSX ships default
 * controls for some cores as <root>/defaults/remaps/<core>/<core>.rmp:
 * the DOS core's makes the gamepad a keyboard. The first time such a
 * core starts, the file is copied to <remaps>/<core>/<core>.rmp unless
 * the user has one there, and <core>.rmp.default is written beside it
 * to say it was offered. From then on nothing is copied: a remap the
 * user changed or removed stays as they left it, also after an update.
 * root: USRDIR. remaps: the user's remap directory.
 * core: the core's library_name */
void retrorsx_default_remap(const char *root, const char *remaps,
      const char *core);

RETRO_END_DECLS

#endif
