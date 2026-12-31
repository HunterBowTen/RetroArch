/* RetroRSX: the order of the systems in the menu, and the names it shows
 * SPDX-License-Identifier: GPL-3.0-or-later */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <boolean.h>
#include <retro_miscellaneous.h>
#include <compat/strl.h>
#include <file/file_path.h>
#include <lists/string_list.h>
#include <streams/file_stream.h>
#include <string/stdstring.h>

#include "system_order.h"

/* The systems of the menu's lists, the most popular first: the order
 * until the user moves a list */
static const char *const system_order_default[] = {
   "Nintendo - GameCube",
   "Nintendo - Nintendo 64",
   "Sony - PlayStation",
   "Sega - Dreamcast",
   "DOS",
   "Nintendo - Super Nintendo Entertainment System",
   "Nintendo - Game Boy Advance",
   "Sega - Mega Drive - Genesis",
   "Nintendo - Nintendo Entertainment System",
   "Nintendo - Game Boy Color",
   "Nintendo - Game Boy",
   "MAME 2003-Plus",
   "SNK - Neo Geo",
   "Capcom - CPS-1 and CPS-2",
   "Sega - Mega-CD - Sega CD",
   "Sega - Master System - Mark III",
   "Sega - Game Gear",
   "NEC - PC Engine - TurboGrafx 16",
   "NEC - PC Engine CD - TurboGrafx-CD",
   "DOOM",
   "Atari - 2600",
   "Sega - 32X",
   "SNK - Neo Geo Pocket Color",
   "SNK - Neo Geo Pocket",
   "SNK - Neo Geo CD",
   "Commodore - 64",
   "Commodore - Amiga",
   "Sinclair - ZX Spectrum",
   "Microsoft - MSX",
   "Amstrad - CPC",
   "Nintendo - Family Computer Disk System",
   "Bandai - WonderSwan Color",
   "Bandai - WonderSwan",
   "Nintendo - Virtual Boy",
   "Atari - Lynx",
   "Atari - 7800",
   "Coleco - ColecoVision",
   "Sega - SG-1000",
   "NEC - PC Engine SuperGrafx",
   "Atari - 8-bit Family",
   "Mattel - Intellivision",
   "GCE - Vectrex",
   "Nintendo - Pokemon Mini",
   "Handheld Electronic Game"
};
#define SYSTEM_ORDER_DEFAULTS \
   (sizeof(system_order_default) / sizeof(system_order_default[0]))

/* The order in use, names without ".lpl": read once, then kept */
static struct string_list *system_order;

/* Where name is in the order, or its size */
static size_t system_order_find(const struct string_list *order,
      const char *name, size_t len)
{
   size_t i;
   for (i = 0; i < order->size; i++)
      if (     !strncmp(order->elems[i].data, name, len)
            && !order->elems[i].data[len])
         return i;
   return order->size;
}

/* Puts a copy of name at index at, moving the later names down */
static bool system_order_insert(struct string_list *order, size_t at,
      const char *name, size_t len)
{
   union string_list_elem_attr attr;
   struct string_list_elem elem;

   attr.i = 0;
   if (!string_list_append_n(order, name, (unsigned)len, attr))
      return false;
   elem = order->elems[order->size - 1];
   memmove(&order->elems[at + 1], &order->elems[at],
         (order->size - 1 - at) * sizeof(elem));
   order->elems[at] = elem;
   return true;
}

/* A system the saved order does not know (a later release brought it)
 * goes after the one before it in the default order */
static void system_order_add_defaults(struct string_list *order)
{
   size_t i;
   size_t at = 0;

   for (i = 0; i < SYSTEM_ORDER_DEFAULTS; i++)
   {
      const char *name = system_order_default[i];
      size_t len       = strlen(name);
      size_t found     = system_order_find(order, name, len);

      if (found < order->size)
         at = found + 1;
      else if (system_order_insert(order, at, name, len))
         at++;
   }
}

static struct string_list *system_order_get(const char *dir)
{
   char path[PATH_MAX_LENGTH];
   void *buf   = NULL;
   int64_t len = 0;

   if (system_order)
      return system_order;
   if (!(system_order = string_list_new()))
      return NULL;

   fill_pathname_join(path, dir, RETRORSX_SYSTEM_ORDER_FILE, sizeof(path));
   if (     path_is_valid(path)
         && filestream_read_file(path, &buf, &len)
         && buf)
   {
      const char *text = (const char*)buf;
      const char *end  = text + len;

      while (text < end)
      {
         const char *eol = (const char*)memchr(text, '\n', end - text);
         size_t n;
         if (!eol)
            eol = end;
         n = (size_t)(eol - text);
         if (n && text[n - 1] == '\r')
            n--;
         if (n && system_order_find(system_order, text, n) == system_order->size)
            system_order_insert(system_order, system_order->size, text, n);
         text = eol + 1;
      }
   }
   if (buf)
      free(buf);

   system_order_add_defaults(system_order);
   return system_order;
}

static bool system_order_save(const struct string_list *order, const char *dir)
{
   char path[PATH_MAX_LENGTH];
   size_t i;
   size_t len = 0;
   char *text = NULL;
   bool ok    = false;

   for (i = 0; i < order->size; i++)
      len += strlen(order->elems[i].data) + 1;
   if (!(text = (char*)malloc(len + 1)))
      return false;
   len = 0;
   for (i = 0; i < order->size; i++)
   {
      size_t n = strlen(order->elems[i].data);
      memcpy(text + len, order->elems[i].data, n);
      text[len + n] = '\n';
      len += n + 1;
   }

   fill_pathname_join(path, dir, RETRORSX_SYSTEM_ORDER_FILE, sizeof(path));
   ok = filestream_write_file_atomic(path, text, (int64_t)len);
   free(text);
   return ok;
}

/* The length of a list's name without ".lpl", 0 for another file */
static size_t system_order_name_len(const char *file)
{
   size_t len = file ? strlen(file) : 0;
   if (len > 4 && string_is_equal_noncase(file + len - 4, ".lpl"))
      return len - 4;
   return 0;
}

void retrorsx_system_order_sort(struct string_list *list, const char *dir)
{
   size_t i, j;
   size_t front                    = 0;
   const struct string_list *order = (list && dir) ? system_order_get(dir) : NULL;

   if (!order)
      return;

   for (i = 0; i < order->size && front < list->size; i++)
   {
      const char *name = order->elems[i].data;
      size_t len       = strlen(name);

      for (j = front; j < list->size; j++)
      {
         const char *file = list->elems[j].data
               ? path_basename_nocompression(list->elems[j].data) : NULL;
         if (     file
               && !strncmp(file, name, len)
               && string_is_equal_noncase(file + len, ".lpl"))
         {
            struct string_list_elem elem = list->elems[j];
            memmove(&list->elems[front + 1], &list->elems[front],
                  (j - front) * sizeof(elem));
            list->elems[front++] = elem;
            break;
         }
      }
   }
}

bool retrorsx_system_order_move(const char *dir, const char *const *shown,
      size_t count, size_t from, size_t to)
{
   size_t i, at, len, other_len;
   size_t after              = 0;
   struct string_list *order = NULL;
   struct string_list_elem elem;

   if (!dir || !*dir || !shown || from >= count || to >= count || from == to)
      return false;
   len       = system_order_name_len(shown[from]);
   other_len = system_order_name_len(shown[to]);
   if (!len || !other_len || !(order = system_order_get(dir)))
      return false;

   /* A list the order does not know, one the user made, takes the place
    * the menu shows it at: after the list above it */
   for (i = 0; i < count; i++)
   {
      size_t n = system_order_name_len(shown[i]);
      if (!n)
         continue;
      at = system_order_find(order, shown[i], n);
      if (at == order->size && !system_order_insert(order, after, shown[i], n))
         return false;
      after = system_order_find(order, shown[i], n) + 1;
   }

   at   = system_order_find(order, shown[from], len);
   elem = order->elems[at];
   memmove(&order->elems[at], &order->elems[at + 1],
         (order->size - 1 - at) * sizeof(elem));
   order->size--;
   at   = system_order_find(order, shown[to], other_len);
   if (to > from)
      at++;
   memmove(&order->elems[at + 1], &order->elems[at],
         (order->size - at) * sizeof(elem));
   order->elems[at] = elem;
   order->size++;

   return system_order_save(order, dir);
}

void retrorsx_system_label(char *name, size_t size)
{
   static const char maker[] = "Sony - ";
   static const char psx[]   = "PlayStation";
   char *s                   = name;
   size_t len;

   if (!name)
      return;
   if (!strncmp(s, maker, sizeof(maker) - 1))
      s += sizeof(maker) - 1;
   if (strncmp(s, psx, sizeof(psx) - 1))
      return;
   s += sizeof(psx) - 1;
   /* "PlayStation" and "PlayStation (Network)", not "PlayStation 2" */
   if (*s && !(s[0] == ' ' && s[1] == '('))
      return;
   len = strlen(s);
   if ((size_t)(s - name) + len + 3 > size)
      return;
   memmove(s + 2, s, len + 1);
   s[0] = ' ';
   s[1] = '1';
}
