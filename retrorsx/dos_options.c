/* RetroRSX: the DOS core's saved options after the update to the core
 * with a recompiler
 * SPDX-License-Identifier: GPL-3.0-or-later */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <boolean.h>
#include <streams/file_stream.h>
#include <string/stdstring.h>

#include "dos_options.h"
#include "../verbosity.h"

/* An options file is about 2 KiB */
#define DOS_OPTIONS_MAX 0x10000

#define DOS_ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

/* Options only the new core has. RetroArch writes every option of the
 * running core when it saves the file, so a file with one of these was
 * saved with the new core: what it says is the user's choice, the old
 * values included. This is what makes the reset happen once */
static const char *const dos_new_keys[] = {
   "dosbox_svn_virtual_keyboard",
   "dosbox_svn_exit_on_program_end"
};

/* The old core's PS3 defaults, 5 x 1000 cycles, and what the first two
 * become: the new core's defaults. These decide: all five must be there
 * with the old value. The last comes along: where it is off, as it was
 * by default, the same pass turns the right stick into the mouse, which
 * RetroRSX's default controls for this core count on; any other value,
 * or no such line, changes nothing and stops nothing */
static const struct
{
   const char *key;
   const char *old;
   const char *now;
   bool decides;
} dos_values[] = {
   { "dosbox_svn_cpu_core",              "normal", "dynamic", true  },
   { "dosbox_svn_cpu_cycles_mode",       "fixed",  "max",     true  },
   { "dosbox_svn_cpu_cycles",            "5",      NULL,      true  },
   { "dosbox_svn_cpu_cycles_multiplier", "1000",   NULL,      true  },
   { "dosbox_svn_cpu_cycles_fine",       "0",      NULL,      true  },
   { "dosbox_svn_emulated_mouse",        "false",  "true",    false }
};

static bool dos_is(const char *s, size_t len, const char *word)
{
   return strlen(word) == len && !memcmp(s, word, len);
}

/* A line "key = "value"", as RetroArch writes it; the quotes may be
 * missing. s to end is one line without its line break */
static bool dos_line(const char *s, const char *end,
      const char **key, size_t *key_len,
      const char **value, size_t *value_len)
{
   const char *p;

   while (s < end && (*s == ' ' || *s == '\t'))
      s++;
   for (p = s; p < end && !strchr(" \t=#\"\r", *p); p++);
   if (p == s)
      return false;
   *key     = s;
   *key_len = (size_t)(p - s);

   while (p < end && (*p == ' ' || *p == '\t'))
      p++;
   if (p == end || *p++ != '=')
      return false;
   while (p < end && (*p == ' ' || *p == '\t'))
      p++;

   if (p < end && *p == '"')
   {
      const char *q = (const char*)memchr(p + 1, '"', (size_t)(end - p - 1));
      if (!q)
         return false;
      *value     = p + 1;
      *value_len = (size_t)(q - p - 1);
      return true;
   }
   *value = p;
   while (p < end && !strchr(" \t#\r", *p))
      p++;
   *value_len = (size_t)(p - *value);
   return true;
}

void retrorsx_dos_options(const char *core, const char *path)
{
   const char *at[DOS_ARRAY_SIZE(dos_values)];
   bool seen[DOS_ARRAY_SIZE(dos_values)];
   void *buf     = NULL;
   char *out     = NULL;
   int64_t len   = 0;
   const char *s, *end, *line, *from;
   size_t i, n;

   if (   !core || !path || !*path
       || !string_is_equal(core, "DOSBox-SVN")
       || !filestream_exists(path)
       || !filestream_read_file(path, &buf, &len))
      return;
   s   = (const char*)buf;
   end = s + len;
   if (len <= 0 || len > DOS_OPTIONS_MAX || memchr(s, '\0', (size_t)len))
      goto done;
   memset((void*)at, 0, sizeof(at));
   memset(seen, 0, sizeof(seen));

   for (line = s; line < end; line++)
   {
      const char *key, *value;
      size_t key_len, value_len;
      const char *eol = (const char*)memchr(line, '\n', (size_t)(end - line));

      if (!eol)
         eol = end;
      if (dos_line(line, eol, &key, &key_len, &value, &value_len))
      {
         for (i = 0; i < DOS_ARRAY_SIZE(dos_new_keys); i++)
            if (dos_is(key, key_len, dos_new_keys[i]))
               goto done;
         for (i = 0; i < DOS_ARRAY_SIZE(dos_values); i++)
         {
            if (!dos_is(key, key_len, dos_values[i].key))
               continue;
            /* A key that is there twice is not a file RetroArch wrote,
             * and another value is the user's */
            if (seen[i])
               goto done;
            seen[i] = true;
            if (dos_is(value, value_len, dos_values[i].old))
               at[i] = value;
            else if (dos_values[i].decides)
               goto done;
         }
      }
      line = eol;
   }
   for (i = 0; i < DOS_ARRAY_SIZE(dos_values); i++)
      if (!at[i] && dos_values[i].decides)
         goto done;

   /* The same bytes, with the new words in place of the old ones */
   n = (size_t)len;
   for (i = 0; i < DOS_ARRAY_SIZE(dos_values); i++)
      if (dos_values[i].now)
         n += strlen(dos_values[i].now);
   if (!(out = (char*)malloc(n)))
      goto done;
   n    = 0;
   from = s;
   while (from < end)
   {
      /* The next value to replace, in the file's order */
      size_t next = DOS_ARRAY_SIZE(dos_values);
      for (i = 0; i < DOS_ARRAY_SIZE(dos_values); i++)
         if (   dos_values[i].now && at[i] && at[i] >= from
             && (next == DOS_ARRAY_SIZE(dos_values) || at[i] < at[next]))
            next = i;
      if (next == DOS_ARRAY_SIZE(dos_values))
      {
         memcpy(out + n, from, (size_t)(end - from));
         n += (size_t)(end - from);
         break;
      }
      memcpy(out + n, from, (size_t)(at[next] - from));
      n += (size_t)(at[next] - from);
      memcpy(out + n, dos_values[next].now, strlen(dos_values[next].now));
      n += strlen(dos_values[next].now);
      from = at[next] + strlen(dos_values[next].old);
   }

   if (filestream_write_file_atomic(path, out, (int64_t)n))
      RARCH_LOG("[Core] \"%s\" said the interpreter and 5000 fixed cycles,"
            " the defaults of the DOS core before: it now says the dynamic"
            " core and automatic cycles.\n", path);
   else
      RARCH_WARN("[Core] \"%s\" could not be updated for the new DOS"
            " core.\n", path);

done:
   free(out);
   free(buf);
}
