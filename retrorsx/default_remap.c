/* RetroRSX: a core's default controls (remap file), given once
 * SPDX-License-Identifier: GPL-3.0-or-later */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <boolean.h>
#include <file/file_path.h>
#include <retro_miscellaneous.h>
#include <streams/file_stream.h>

#include "default_remap.h"
#include "../verbosity.h"

/* A remap file is about 2 KiB */
#define DEFAULT_REMAP_MAX 0x10000

void retrorsx_default_remap(const char *root, const char *remaps,
      const char *core)
{
   static const char note[] =
      "RetroRSX offered its default controls for this core once."
      " Delete this file to get them again when there is no .rmp"
      " beside it.\n";
   char *src;
   char *dir;
   char *dst;
   char *mark;
   void *buf   = NULL;
   int64_t len = 0;

   if (   !root || !*root || !remaps || !*remaps || !core || !*core
       || strpbrk(core, "/\\"))
      return;
   if (!(src = (char*)malloc(4 * PATH_MAX_LENGTH)))
      return;
   dir  = src + PATH_MAX_LENGTH;
   dst  = dir + PATH_MAX_LENGTH;
   mark = dst + PATH_MAX_LENGTH;

   fill_pathname_join(dir, root, "defaults/remaps", PATH_MAX_LENGTH);
   fill_pathname_join(dst, dir, core, PATH_MAX_LENGTH);
   fill_pathname_join(src, dst, core, PATH_MAX_LENGTH);
   strlcat(src, ".rmp", PATH_MAX_LENGTH);
   if (!path_is_valid(src))
      goto done;

   fill_pathname_join(dir, remaps, core, PATH_MAX_LENGTH);
   fill_pathname_join(dst, dir, core, PATH_MAX_LENGTH);
   strlcat(dst, ".rmp", PATH_MAX_LENGTH);
   strlcpy(mark, dst, PATH_MAX_LENGTH);
   strlcat(mark, ".default", PATH_MAX_LENGTH);
   if (path_is_valid(mark))
      goto done;

   if (!path_is_valid(dst))
   {
      /* Without the copy there is no mark either: the next start
       * tries again */
      if (   !filestream_read_file(src, &buf, &len)
          || len <= 0 || len > DEFAULT_REMAP_MAX
          || !path_mkdir(dir)
          || !filestream_write_file_atomic(dst, buf, len))
      {
         RARCH_WARN("[Remap] The default controls \"%s\" could not be"
               " copied to \"%s\".\n", src, dst);
         goto done;
      }
      RARCH_LOG("[Remap] No remap file for this core yet: its default"
            " controls are now in \"%s\".\n", dst);
   }
   else if (!path_mkdir(dir))
      goto done;
   filestream_write_file(mark, note, (int64_t)(sizeof(note) - 1));

done:
   free(buf);
   free(src);
}
