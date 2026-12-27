/* RetroRSX: games from a PS3 Net Server share (the library is
 * RetroRSX's src/net-share, linked when HAVE_PS3_NET_SHARE is set)
 * SPDX-License-Identifier: GPL-3.0-or-later */

#ifndef RETRORSX_NET_SHARE_H
#define RETRORSX_NET_SHARE_H

#include <stddef.h>

#include <boolean.h>
#include <retro_common_api.h>

RETRO_BEGIN_DECLS

/* The ending of a network list's name before ".lpl": the share's games
 * get lists of their own, beside the lists of the drives */
#define RETRORSX_NET_SHARE_LIST_MARK " (Network"

/* Hands the address, port and timeout of the settings to the library.
 * Contacts nobody: the share is first used when the user opens it,
 * starts a game from it or asks for a test. Called once the
 * configuration is read and when one of the three changes. */
void retrorsx_net_share_apply(void);

/* Settings, Network, Test PS3 Net Server Connection: connects, lists the
 * share's top folder and shows what was found, or why not. Waits one
 * timeout at most. */
void retrorsx_net_share_test(void);

/* Settings, Network, Add Games From the PS3 Net Server: makes or
 * refreshes a list for every system whose folder on the share holds
 * games ("ROMS/<folder>" as on a USB drive, and "PSXISO"), as a task
 * that shows its progress and can be cancelled. A list whose scan lost
 * the connection is put back as it was. */
void retrorsx_net_share_scan(void);

/* A network list's name (len characters, without ".lpl") made the name
 * of its system, whose icon and box art it shows: the network ending is
 * cut off. Returns the new length. */
size_t retrorsx_net_share_system_name(char *name, size_t len);

/* When the folder at path is on the share and could not be listed
 * because the server could not be used: why, written to s and returned,
 * for the file browser to show in place of "Directory Not Found". NULL
 * for any other folder, and for one the server does not have. */
const char *retrorsx_net_share_why(const char *path, char *s, size_t len);

RETRO_END_DECLS

#endif
