/* RetroRSX: the system game lists made and kept up to date at start
 * SPDX-License-Identifier: GPL-3.0-or-later */

#ifndef RETRORSX_PLAYLISTS_H
#define RETRORSX_PLAYLISTS_H

#include <boolean.h>
#include <retro_common_api.h>

RETRO_BEGIN_DECLS

/* Copies root's defaults/playlists to the user's playlist directory
 * for each system whose ROMS folder on a drive holds something, skipping
 * playlists the user has, and removes the empty ones whose folder is
 * empty or gone. First points lists whose drive has another path now
 * at the new one */
void ps3_user_playlists_seed(const char *root);

/* Makes the list dst from the template src for a system that has games
 * on no drive: its folder is the one on the internal drive, where a
 * drive's games of the system are looked for until a drive has some.
 * For the scan of the PS3 Net Server share, whose games go into the
 * system's own list. False when it could not be written. */
bool ps3_playlist_seed_absent(const char *src, const char *dst);

RETRO_END_DECLS

#endif
