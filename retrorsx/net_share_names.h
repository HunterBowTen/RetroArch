/* RetroRSX: the folders of a PS3 Net Server share that hold a system's
 * games, and the share's games in a system's game list
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * A share made for RetroRSX has the folders of a USB drive: ROMS/snes,
 * ROMS/megadrive. A share made for webMAN MOD has webMAN's: ROMS/SNES,
 * ROMS/GENESIS. Both are taken, in any spelling of upper and lower case,
 * so a share that webMAN already uses needs no renaming.
 *
 * Only libc is used: the file is also compiled and tested on a computer
 * (RetroRSX's tests/net-share/names_test.c). Included by net_share.c
 * and playlists.c: each uses a part of it. */

#ifndef RETRORSX_NET_SHARE_NAMES_H
#define RETRORSX_NET_SHARE_NAMES_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __GNUC__
#define RNS_FN __attribute__((unused)) static
#else
#define RNS_FN static
#endif

/* webMAN MOD's names for a system's folder under ROMS.
 *
 * Left: the folder of RetroRSX's list of the system (the "@ROMS@/..." of
 * its template in defaults/playlists, the table PLAYLISTS of RetroRSX's
 * scripts/playlists.py). Right: the folders webMAN MOD looks for,
 * separated by spaces. They are the names of roms_path[] in webMAN MOD's
 * include/scan/games_xml.h; which emulator each one stands for is in its
 * _Projects_/pkglaunch/main.c. A name webMAN spells like ours but in
 * capitals (N64, SEGACD, MSX) needs no row: case never matters.
 *
 * To add a name, add it to the row of its system, or add a row. Only
 * systems RetroRSX has a list for; a folder that could hold several
 * systems' games (FBA, FBNEO, PICO) is left out on purpose. */
static const struct
{
   const char *folder;
   const char *webman;
} retrorsx_net_share_webman[] = {
   { "nes",           "FCEUMM NESTOPIA QNES" },
   { "snes",          "MSNES SNES9X SNES9X2005 SNES9X2010 SNES9X_NEXT" },
   { "gb",            "GBC GAMBATTE GEARBOY TGBDUAL" },
   { "gba",           "VBA MGBA" },
   { "virtualboy",    "VBOY" },
   { "gameandwatch",  "GW" },
   { "megadrive",     "GENESIS GEN MEGAD" },
   { "mastersystem",  "MASTER" },
   { "gamegear",      "GG" },
   { "pcengine",      "PCE PCECD" },
   { "supergrafx",    "SGX" },
   { "ngp",           "NGPC" },
   { "neogeocd",      "NEOCD" },
   { "neogeo",        "NEO" },
   { "wonderswan",    "WSWAM WSWAMC" },
   { "atari2600",     "ATARI STELLA" },
   { "atarilynx",     "LYNX HANDY" },
   { "intellivision", "INTV" },
   { "vectrex",       "VECX" },
   { "colecovision",  "COLECO" },
   { "arcade",        "MAME MAME2003 MAMEPLUS" },
   { "msx",           "MSX2 BMSX FMSX" },
   { "c64",           "X64 X64SC VICE" },
   { "zxspectrum",    "FUSE" },
   { "amstradcpc",    "CAP32" },
   { "ports/doom",    "DOOM" }
};

static char rns_lower(char c)
{
   return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
}

/* The first n characters of a are all of b, upper and lower case alike */
static int rns_same_n(const char *a, size_t n, const char *b)
{
   size_t i;
   if (strlen(b) != n)
      return 0;
   for (i = 0; i < n; i++)
      if (rns_lower(a[i]) != rns_lower(b[i]))
         return 0;
   return 1;
}

/* Two names alike but for upper and lower case */
RNS_FN int retrorsx_net_share_same(const char *a, const char *b)
{
   return rns_same_n(a, strlen(a), b);
}

/* Whether the folder named found, in ROMS, holds the games of the system
 * whose folder on a USB drive is folder ("snes", "ports/doom"): it is
 * that name or one of webMAN MOD's for it, in any case. A folder with a
 * "/" matches by its webMAN names only; the caller walks its parts. */
RNS_FN int retrorsx_net_share_folder_is(const char *folder, const char *found)
{
   size_t i;
   if (!strchr(folder, '/') && retrorsx_net_share_same(folder, found))
      return 1;
   for (i = 0; i < sizeof(retrorsx_net_share_webman)
         / sizeof(retrorsx_net_share_webman[0]); i++)
   {
      const char *at = retrorsx_net_share_webman[i].webman;
      if (strcmp(retrorsx_net_share_webman[i].folder, folder))
         continue;
      while (*at)
      {
         const char *end = strchr(at, ' ');
         size_t n        = end ? (size_t)(end - at) : strlen(at);
         if (rns_same_n(at, n, found))
            return 1;
         at += n;
         while (*at == ' ')
            at++;
      }
   }
   return 0;
}

/* ---- a game list's text (.lpl, as RetroArch writes it) ---- */

/* p is at a '"': the character after the string's closing '"', or NULL */
static const char *rns_string_end(const char *p)
{
   for (p++; *p; p++)
   {
      if (*p == '\\' && p[1])
         p++;
      else if (*p == '"')
         return p + 1;
   }
   return NULL;
}

/* p is at a '{' or '[': the character after its closing bracket, or
 * NULL when the text ends first */
static const char *rns_block_end(const char *p)
{
   int depth = 0;
   while (*p)
   {
      if (*p == '"')
      {
         if (!(p = rns_string_end(p)))
            return NULL;
         continue;
      }
      if (*p == '{' || *p == '[')
         depth++;
      else if ((*p == '}' || *p == ']') && --depth == 0)
         return p + 1;
      p++;
   }
   return NULL;
}

/* The value of the first key named so in [p, end), quotes included, its
 * length in *len; NULL when there is none or it is not a string */
static const char *rns_value(const char *p, const char *end,
      const char *key, size_t *len)
{
   size_t klen = strlen(key);
   while (p < end)
   {
      const char *q;
      if (*p != '"')
      {
         p++;
         continue;
      }
      if (!(q = rns_string_end(p)) || q > end)
         return NULL;
      if ((size_t)(q - p) == klen + 2 && !memcmp(p + 1, key, klen))
      {
         const char *v = q;
         while (v < end && (*v == ' ' || *v == '\t' || *v == '\r' || *v == '\n'))
            v++;
         if (v < end && *v == ':')
         {
            for (v++; v < end && (*v == ' ' || *v == '\t' || *v == '\r'
                  || *v == '\n'); v++);
            if (v < end && *v == '"' && (q = rns_string_end(v)) && q <= end)
            {
               *len = (size_t)(q - v);
               return v;
            }
            return NULL;
         }
      }
      p = q;
   }
   return NULL;
}

/* The "[" of the list's games and the character after its "]" */
static const char *rns_items(const char *text, const char **end)
{
   const char *at = strstr(text, "\"items\"");
   if (!at || !(at = strchr(at, '[')) || !(*end = rns_block_end(at)))
      return NULL;
   return at;
}

static uint32_t rns_hash(const char *p, size_t n)
{
   uint32_t h = 0x811C9DC5u;
   while (n--)
      h = (h ^ (uint8_t)*p++) * 0x01000193u;
   return h;
}

struct rns_seen
{
   const char **at;
   size_t *len;
   size_t size;   /* a power of two */
};

/* True when the path was seen before; it is remembered otherwise */
static int rns_seen_add(struct rns_seen *seen, const char *p, size_t n)
{
   size_t i = rns_hash(p, n) & (seen->size - 1);
   while (seen->at[i])
   {
      if (seen->len[i] == n && !memcmp(seen->at[i], p, n))
         return 1;
      i = (i + 1) & (seen->size - 1);
   }
   seen->at[i]  = p;
   seen->len[i] = n;
   return 0;
}

RNS_FN size_t rns_count_games(const char *at, const char *end)
{
   size_t n = 0;
   for (at++; at < end; at++)
   {
      if (*at == '{')
      {
         const char *q = rns_block_end(at);
         if (!q)
            break;
         n++;
         at = q - 1;
      }
   }
   return n;
}

/* ---- the share's games in a system's own list ---- */

/* What marks a game of the share in a list: its label starts with this,
 * and its path with the share's folder */
#define RETRORSX_NET_SHARE_LABEL_MARK "[ps3net] "
#define RETRORSX_NET_SHARE_PATH_MARK  "/ps3net:/"

/* A label without the mark: the name box art and the like go by */
RNS_FN const char *retrorsx_net_share_plain_label(const char *label)
{
   size_t n = sizeof(RETRORSX_NET_SHARE_LABEL_MARK) - 1;
   return (label && !strncmp(label, RETRORSX_NET_SHARE_LABEL_MARK, n))
      ? label + n : label;
}

/* Whether a path is on the share */
RNS_FN int retrorsx_net_share_path_is(const char *path)
{
   return path && !strncmp(path, RETRORSX_NET_SHARE_PATH_MARK,
         sizeof(RETRORSX_NET_SHARE_PATH_MARK) - 1);
}

/* v is a value as rns_value() gives it, quotes included */
RNS_FN int rns_value_on_share(const char *v, size_t n)
{
   size_t m = sizeof(RETRORSX_NET_SHARE_PATH_MARK) - 1;
   return v && n >= m + 2 && !memcmp(v + 1, RETRORSX_NET_SHARE_PATH_MARK, m);
}

struct rns_out
{
   char *s;
   size_t used;
   size_t cap;
   int failed;
};

static void rns_put(struct rns_out *o, const char *p, size_t n)
{
   if (o->failed)
      return;
   if (o->used + n + 1 > o->cap)
   {
      size_t cap = (o->used + n + 1) * 2;
      char *s    = (char*)realloc(o->s, cap);
      if (!s)
      {
         o->failed = 1;
         return;
      }
      o->s   = s;
      o->cap = cap;
   }
   memcpy(o->s + o->used, p, n);
   o->used        += n;
   o->s[o->used]   = '\0';
}

/* One game of a scan of the share, [p, q), written as a game of the
 * system's list: its label gets the mark (an empty one becomes the
 * file's name), and the list it says it is of becomes main_name */
static void rns_put_marked(struct rns_out *o, const char *p, const char *q,
      const char *main_name)
{
   size_t ln = 0, pn = 0, dn = 0;
   const char *label = rns_value(p, q, "label", &ln);
   const char *path  = rns_value(p, q, "path", &pn);
   const char *db    = rns_value(p, q, "db_name", &dn);
   const char *at    = p;

   if (db && label && db < label)
      db = NULL;   /* not as RetroArch writes it: left as it is */
   if (label)
   {
      rns_put(o, at, (size_t)(label + 1 - at));
      rns_put(o, RETRORSX_NET_SHARE_LABEL_MARK,
            sizeof(RETRORSX_NET_SHARE_LABEL_MARK) - 1);
      if (ln == 2 && path)
      {
         /* the file's name without its folder and its ending */
         const char *end  = path + pn - 1;
         const char *name = end;
         const char *dot  = NULL;
         const char *c;
         while (name > path + 1 && name[-1] != '/')
            name--;
         for (c = name; c < end; c++)
            if (*c == '.')
               dot = c;
         rns_put(o, name, (size_t)((dot && dot > name ? dot : end) - name));
      }
      at = label + 1;
   }
   if (db)
   {
      rns_put(o, at, (size_t)(db + 1 - at));
      rns_put(o, main_name, strlen(main_name));
      at = db + dn - 1;
   }
   rns_put(o, at, (size_t)(q - at));
}

/* The system's list with the share's games as a scan just found them.
 * main_text is the list; extra are n lists, each the scan of one of the
 * system's folders on the share. In the new text, for free():
 * - the games of main that are not on the share are as they were, in
 *   their order;
 * - main's games of the share that no scan found are gone;
 * - a game of the share that main already had is as it was (its label,
 *   which the user may have changed, and its core);
 * - a new one is taken from its scan, its label marked "[ps3net] ".
 * A game is told by its path, letter for letter; the same path in two
 * scans is one game. With verbatim, the games of extra are taken as
 * they are (they are marked already). With n 0 the share's games go.
 * *games is the number of the share's games in the new text. NULL when
 * main is no list or memory ran out: main is then right as it is. */
RNS_FN char *retrorsx_net_share_mix(const char *main_text,
      const char *const *extra, unsigned n, const char *main_name,
      int verbatim, unsigned *games)
{
   struct rns_seen seen;   /* the share's games written */
   struct rns_seen old;    /* main's games of the share, by path */
   const char **old_at   = NULL;   /* their "{", by the slot in old */
   const char *m_end     = NULL;
   const char *m_at      = rns_items(main_text, &m_end);
   const char *p;
   struct rns_out o;
   size_t total          = 0;
   size_t slot;
   unsigned e;
   int first             = 1;

   memset(&seen, 0, sizeof(seen));
   memset(&old, 0, sizeof(old));
   memset(&o, 0, sizeof(o));
   *games = 0;
   if (!m_at)
      return NULL;
   total = rns_count_games(m_at, m_end);
   for (e = 0; e < n; e++)
   {
      const char *e_end = NULL;
      const char *e_at  = extra[e] ? rns_items(extra[e], &e_end) : NULL;
      if (e_at)
         total += rns_count_games(e_at, e_end);
   }
   seen.size = 64;
   while (seen.size < total * 2 + 1)
      seen.size *= 2;
   old.size  = seen.size;
   seen.at   = (const char**)calloc(seen.size, sizeof(*seen.at));
   seen.len  = (size_t*)calloc(seen.size, sizeof(*seen.len));
   old.at    = (const char**)calloc(old.size, sizeof(*old.at));
   old.len   = (size_t*)calloc(old.size, sizeof(*old.len));
   old_at    = (const char**)calloc(old.size, sizeof(*old_at));
   if (!seen.at || !seen.len || !old.at || !old.len || !old_at)
      goto fail;

   /* main up to the "[" of its games, then its own games */
   rns_put(&o, main_text, (size_t)(m_at + 1 - main_text));
   for (p = m_at + 1; p < m_end - 1; p++)
   {
      size_t vn = 0;
      const char *q, *v;
      if (*p != '{')
         continue;
      if (!(q = rns_block_end(p)))
         goto fail;
      v = rns_value(p, q, "path", &vn);
      if (rns_value_on_share(v, vn))
      {
         if (!rns_seen_add(&old, v, vn))
         {
            slot = rns_hash(v, vn) & (old.size - 1);
            while (old.at[slot] != v)
               slot = (slot + 1) & (old.size - 1);
            old_at[slot] = p;
         }
      }
      else
      {
         rns_put(&o, first ? "\n    " : ",\n    ", first ? 5 : 6);
         rns_put(&o, p, (size_t)(q - p));
         first = 0;
      }
      p = q - 1;
   }

   for (e = 0; e < n; e++)
   {
      const char *e_end = NULL;
      const char *e_at  = extra[e] ? rns_items(extra[e], &e_end) : NULL;
      if (!e_at)
         continue;
      for (p = e_at + 1; p < e_end - 1; p++)
      {
         size_t vn = 0;
         const char *q, *v;
         const char *had = NULL;
         if (*p != '{')
            continue;
         if (!(q = rns_block_end(p)))
            goto fail;
         v = rns_value(p, q, "path", &vn);
         if (rns_value_on_share(v, vn) && !rns_seen_add(&seen, v, vn))
         {
            slot = rns_hash(v, vn) & (old.size - 1);
            while (old.at[slot])
            {
               if (old.len[slot] == vn && !memcmp(old.at[slot], v, vn))
               {
                  had = old_at[slot];
                  break;
               }
               slot = (slot + 1) & (old.size - 1);
            }
            rns_put(&o, first ? "\n    " : ",\n    ", first ? 5 : 6);
            if (had)
               rns_put(&o, had, (size_t)(rns_block_end(had) - had));
            else if (verbatim)
               rns_put(&o, p, (size_t)(q - p));
            else
               rns_put_marked(&o, p, q, main_name);
            first = 0;
            (*games)++;
         }
         p = q - 1;
      }
   }
   if (!first)
      rns_put(&o, "\n  ", 3);
   rns_put(&o, m_end - 1, strlen(m_end - 1));
   if (o.failed)
      goto fail;
   free(seen.at);
   free(seen.len);
   free(old.at);
   free(old.len);
   free(old_at);
   return o.s;

fail:
   free(seen.at);
   free(seen.len);
   free(old.at);
   free(old.len);
   free(old_at);
   free(o.s);
   *games = 0;
   return NULL;
}

/* How many games a list has on the share, and elsewhere */
RNS_FN void retrorsx_net_share_list_games(const char *text,
      unsigned *on_share, unsigned *elsewhere)
{
   const char *end = NULL;
   const char *at  = rns_items(text, &end);
   const char *p;
   *on_share  = 0;
   *elsewhere = 0;
   if (!at)
      return;
   for (p = at + 1; p < end - 1; p++)
   {
      size_t vn = 0;
      const char *q, *v;
      if (*p != '{')
         continue;
      if (!(q = rns_block_end(p)))
         return;
      /* (not in one call: vn must be set before it is read) */
      v = rns_value(p, q, "path", &vn);
      if (rns_value_on_share(v, vn))
         (*on_share)++;
      else
         (*elsewhere)++;
      p = q - 1;
   }
}


#endif
