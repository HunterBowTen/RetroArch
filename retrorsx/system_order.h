/* RetroRSX: the order of the systems in the menu, and the names it shows
 * SPDX-License-Identifier: GPL-3.0-or-later */

#ifndef RETRORSX_SYSTEM_ORDER_H
#define RETRORSX_SYSTEM_ORDER_H

#include <stddef.h>

#include <boolean.h>
#include <retro_common_api.h>
#include <lists/string_list.h>

RETRO_BEGIN_DECLS

/* The user's order of the lists, one name a line, in the playlist directory */
#define RETRORSX_SYSTEM_ORDER_FILE "menu-order.txt"

/* Moves the lists of a sorted listing of dir, the playlist directory, to
 * its front: in the user's order when they have moved one, else the most
 * popular systems first. Lists in neither keep their places after them */
void retrorsx_system_order_sort(struct string_list *list, const char *dir);

/* The menu shows the lists `shown` ("<name>.lpl" each), in this order,
 * and the user moved the one at `from` to the place of the one at `to`:
 * saves the new order in dir. False when nothing was saved */
bool retrorsx_system_order_move(const char *dir, const char *const *shown,
      size_t count, size_t from, size_t to);

/* The name the menu shows for a list: "PlayStation" is "PlayStation 1".
 * Changes name, a buffer of size bytes, in place */
void retrorsx_system_label(char *name, size_t size);

RETRO_END_DECLS

#endif
