/* RetroRSX: which files a scan for games leaves out of a list
 * SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef RETRORSX_SCAN_RULES_H
#define RETRORSX_SCAN_RULES_H

#include <string.h>

#include <boolean.h>
#include <retro_inline.h>
#include <retro_miscellaneous.h>
#include <file/file_path.h>
#include <lists/string_list.h>
#include <string/stdstring.h>

/* Whether path is a .cue beside a .gdi of the same name, in a scan that
 * lists .gdi files (exts: the scan's extensions, NULL for every file).
 * The two describe one disc, and the .gdi is the whole description: a
 * list with both would show the game twice, so the .cue is left out. */
static INLINE bool retrorsx_scan_cue_has_gdi(const char *path,
      const struct string_list *exts)
{
   char gdi[PATH_MAX_LENGTH];
   const char *ext = path ? path_get_extension(path) : NULL;
   size_t len;

   if (!ext || !string_is_equal_noncase(ext, "cue"))
      return false;
   if (exts && !string_list_find_elem_prefix(exts, ".", "gdi"))
      return false;
   len = (size_t)(ext - path);
   if (len + sizeof("gdi") > sizeof(gdi))
      return false;
   memcpy(gdi, path, len);
   memcpy(gdi + len, "gdi", sizeof("gdi"));
   if (path_is_valid(gdi))
      return true;
   memcpy(gdi + len, "GDI", sizeof("GDI"));
   return path_is_valid(gdi);
}

#endif
