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

/* Add Games From the PS3 Net Server (Main Menu, PS3 Net Server, and
 * Settings, Network): puts the share's games into the list of their
 * system, beside the games of the drives, their labels marked
 * "[ps3net] ". The folders are "ROMS/<folder>" as on a USB drive or as
 * webMAN MOD names it, in any case, and "PSXISO", one more folder of
 * PlayStation. Only a list's games of the share are replaced: one that
 * is still there keeps its label and core, one that is gone goes, the
 * other games are not touched. A system with no list gets one. A task
 * that shows its progress and can be cancelled; a list whose scan lost
 * the connection stays as it was. After a scan that ran to its end, the
 * "(Network)" lists of earlier builds are deleted. */
void retrorsx_net_share_scan(void);

/* Whether a game's path is on the share. Looks at the text only. */
bool retrorsx_net_share_on_share(const char *path);

/* A game's label without the mark of the share, "[ps3net] ": the name
 * its box art goes by. The label itself when it has no mark. */
const char *retrorsx_net_share_label(const char *label);

/* Before a game of a list is started: false, with the reason shown,
 * when its path is on the share and the share cannot be used now (no
 * address, the server does not answer, the file is gone). True for any
 * other path. Asks the server once. */
bool retrorsx_net_share_can_start(const char *path);

/* When the folder at path is on the share and could not be listed
 * because the server could not be used: why, written to s and returned,
 * for the file browser to show in place of "Directory Not Found". NULL
 * for any other folder, and for one the server does not have. */
const char *retrorsx_net_share_why(const char *path, char *s, size_t len);

/* With no address set, a folder of the share cannot be opened: the
 * lines to show in its place, which point to Main Menu, PS3 Net Server,
 * one for each line from 0 until NULL. NULL for every line when an
 * address is set or path is not on the share. */
const char *retrorsx_net_share_howto(const char *path, unsigned line);

/* Main Menu, PS3 Net Server: the steps to set the share up, shown above
 * its settings, one for each line from 0 until NULL. */
const char *retrorsx_net_share_guide(unsigned line);

/* The same screen, Open the Share's Folder: the folder to browse. A
 * server that was down is tried again now. */
const char *retrorsx_net_share_folder(void);

/* Settings, Network, How to Use the PS3 Net Server: shows the step that
 * comes next, by whether an address is set. Contacts nobody. */
void retrorsx_net_share_next_step(void);

RETRO_END_DECLS

#endif
