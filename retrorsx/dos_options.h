/* RetroRSX: the DOS core's saved options after the update to the core
 * with a recompiler
 * SPDX-License-Identifier: GPL-3.0-or-later */

#ifndef RETRORSX_DOS_OPTIONS_H
#define RETRORSX_DOS_OPTIONS_H

#include <retro_common_api.h>

RETRO_BEGIN_DECLS

/* Before a core's options are read. The DOS core up to RetroRSX 0.2.56
 * was an interpreter at 5,000 fixed cycles, and an options file it saved
 * says so, which would keep the new core as slow. A file that still holds
 * exactly those values, and that the new core never wrote, gets the new
 * core's defaults for the CPU core and the cycles mode, and the right
 * stick as the mouse where that was off; everything else in it stays
 * byte for byte. Any other file is left alone.
 * core: the core's library_name. path: its core-wide options file */
void retrorsx_dos_options(const char *core, const char *path);

RETRO_END_DECLS

#endif
