/* RetroRSX: games from a PS3 Net Server share
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * The share is the folder /ps3net:/. The library (RetroRSX's
 * src/net-share) serves it below newlib's file calls, so RetroArch and
 * the cores open its files like any other; this file is what RetroArch
 * itself adds: the settings, the connection test and the scan that
 * makes the game lists. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <boolean.h>
#include <compat/strl.h>
#include <file/file_path.h>
#include <lists/dir_list.h>
#include <lists/string_list.h>
#include <net/net_compat.h>
#include <streams/file_stream.h>
#include <string/stdstring.h>

#include <ps3_net_share.h>

#include "net_share.h"
#include "net_share_names.h"
#include "playlists.h"
#include "../configuration.h"
#include "../defaults.h"
#include "../menu/menu_driver.h"
#include "../runloop.h"
#include "../tasks/tasks_internal.h"
#include "../verbosity.h"

static void net_share_say(const char *msg)
{
   RARCH_LOG("[PS3 Net Server] %s.\n", msg);
}

static int net_share_network_init(void)
{
   return network_init() ? 1 : 0;
}

void retrorsx_net_share_apply(void)
{
   settings_t *settings = config_get_ptr();
   ps3_net_share_log    = net_share_say;
   ps3_net_share_set_network_init(net_share_network_init);
   ps3_net_share_configure(settings->arrays.ps3net_server,
         settings->uints.ps3net_port, settings->uints.ps3net_timeout);
}

static void net_share_tell(const char *msg, bool error)
{
   runloop_msg_queue_push(msg, strlen(msg), 1, 240, true, NULL,
         MESSAGE_QUEUE_ICON_DEFAULT,
         error ? MESSAGE_QUEUE_CATEGORY_ERROR : MESSAGE_QUEUE_CATEGORY_INFO);
}

/* Why the share cannot be used, for the user */
static void net_share_error_text(enum ps3_net_share_error e, char *msg, size_t len)
{
   settings_t *settings = config_get_ptr();
   const char *host     = settings->arrays.ps3net_server;
   unsigned port        = settings->uints.ps3net_port
      ? settings->uints.ps3net_port : PS3_NET_SHARE_PORT;

   switch (e)
   {
      case PS3_NET_SHARE_NOT_SET:
         if (*host)
            snprintf(msg, len, "PS3 Net Server: \"%.80s\" is not an address. "
                  "Enter the computer's name or IP address alone.", host);
         else
            strlcpy(msg, "PS3 Net Server: no address is set. "
                  "Enter it in Main Menu, PS3 Net Server.", len);
         break;
      case PS3_NET_SHARE_NO_NETWORK:
         strlcpy(msg, "PS3 Net Server: the network is not connected. "
               "Check the PS3's network settings.", len);
         break;
      case PS3_NET_SHARE_BAD_ADDRESS:
         snprintf(msg, len, "PS3 Net Server: no computer named %.80s was found. "
               "Try its IP address.", host);
         break;
      case PS3_NET_SHARE_UNREACHABLE:
         snprintf(msg, len, "PS3 Net Server: %.80s does not answer. "
               "Is the computer on, and does its firewall allow port %u?", host, port);
         break;
      case PS3_NET_SHARE_REFUSED:
         snprintf(msg, len, "PS3 Net Server: nothing at %.80s on port %u. "
               "Is ps3netsrv running?", host, port);
         break;
      case PS3_NET_SHARE_LOST:
         strlcpy(msg, "PS3 Net Server: the connection was closed. "
               "Is webMAN using the same server?", len);
         break;
      case PS3_NET_SHARE_BAD_REPLY:
         snprintf(msg, len, "PS3 Net Server: what answers at %.80s on port %u "
               "is not a PS3 Net Server.", host, port);
         break;
      default:
         strlcpy(msg, "PS3 Net Server: the share's folder was not found.", len);
         break;
   }
}

static void net_share_tell_error(enum ps3_net_share_error e)
{
   char msg[256];
   net_share_error_text(e, msg, sizeof(msg));
   net_share_tell(msg, true);
}

/* The share's root, or a folder below it */
static bool net_share_is_path(const char *path)
{
   static const size_t root = STRLEN_CONST(PS3_NET_SHARE_ROOT);
   return path && !strncmp(path, PS3_NET_SHARE_ROOT, root)
         && (path[root] == '\0' || path[root] == '/');
}

const char *retrorsx_net_share_why(const char *path, char *s, size_t len)
{
   if (!net_share_is_path(path))
      return NULL;
   if (!ps3_net_share_enabled())
      net_share_error_text(PS3_NET_SHARE_NOT_SET, s, len);
   /* The folder was asked for a moment ago; a server that answered "no
    * such folder" counts no error */
   else if (ps3_net_share_error_age() < 5000)
      net_share_error_text(ps3_net_share_last_error(), s, len);
   else
      return NULL;
   return s;
}

const char *retrorsx_net_share_howto(const char *path, unsigned line)
{
   /* The steps themselves are on the screen the row after these lines
    * opens: Main Menu, PS3 Net Server */
   static const char *const lines[] = {
      "Games on a computer in your home network (ps3netsrv).",
      "No server address is set yet. Set it up in Main Menu, PS3 Net Server:"
   };
   if (     !net_share_is_path(path)
         || ps3_net_share_enabled()
         || *config_get_ptr()->arrays.ps3net_server
         || line >= ARRAY_SIZE(lines))
      return NULL;
   return lines[line];
}

const char *retrorsx_net_share_guide(unsigned line)
{
   /* The same steps as the row "How to Use the PS3 Net Server" of
    * Settings, Network, and as RetroRSX's docs/ps3netsrv.md. Short: a
    * row of the menu does not wrap. */
   static const char *const lines[] = {
      "1. On your computer, start ps3netsrv (folder with ROMS, PSXISO)",
      "2. Enter the computer's address below",
      "3. Run the connection test",
      "4. Open the share's folder, or add its games to the lists",
      "Home network only: the server has no password"
   };
   return line < ARRAY_SIZE(lines) ? lines[line] : NULL;
}

const char *retrorsx_net_share_folder(void)
{
   /* The user's own action: a server that did not answer a moment ago
    * is tried again at once */
   if (ps3_net_share_enabled())
      ps3_net_share_wake();
   return PS3_NET_SHARE_ROOT_DIR;
}

void retrorsx_net_share_next_step(void)
{
   if (!*config_get_ptr()->arrays.ps3net_server)
      net_share_tell("PS3 Net Server: start ps3netsrv on your computer, "
            "then enter the computer's address in the row below.", false);
   else
      net_share_tell("PS3 Net Server: an address is set. Run the connection test, "
            "then open the share's folder or add its games to the systems' lists.", false);
}

#ifdef RETRORSX_NET_SHARE_MEASURE
/* A test tool, in no release (built with RETRORSX_NET_SHARE_MEASURE=1 in
 * the environment of make): when the share has a file "speed.bin" at its
 * top (16 MiB or more), the connection test logs what requests and reads
 * of it cost on this link. */
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <features/features_cpu.h>

static void net_share_measure(void)
{
   static char buf[65536];
   const char *path = PS3_NET_SHARE_ROOT_DIR "speed.bin";
   struct stat st;
   retro_time_t t;
   unsigned i;
   int fd;
   long got = 0;

   if (stat(path, &st) || st.st_size < (16 << 20) || (fd = open(path, O_RDONLY)) < 0)
      return;
   t = cpu_features_get_time_usec();
   for (i = 0; i < 50; i++)
      stat(path, &st);
   RARCH_LOG("[PS3 Net Server] speed: 50 requests for a file's size: %u ms.\n",
         (unsigned)((cpu_features_get_time_usec() - t) / 1000));
   t = cpu_features_get_time_usec();
   for (i = 0; i < 50; i++)
   {
      lseek(fd, (off_t)((i * 37 % 50) * 262144 + 100), SEEK_SET);
      got += (long)read(fd, buf, 512);
   }
   RARCH_LOG("[PS3 Net Server] speed: 50 reads of 512 bytes, 256 KiB apart: %u ms (%ld bytes).\n",
         (unsigned)((cpu_features_get_time_usec() - t) / 1000), got);
   got = 0;
   lseek(fd, 0, SEEK_SET);
   t = cpu_features_get_time_usec();
   for (i = 0; i < 256; i++)
      got += (long)read(fd, buf, sizeof(buf));
   RARCH_LOG("[PS3 Net Server] speed: 16 MiB in 64 KiB reads: %u ms (%ld bytes).\n",
         (unsigned)((cpu_features_get_time_usec() - t) / 1000), got);
   /* As a game reads a disc image: a sector of 2,352 bytes every 7 ms
    * (150 a second, a drive at double speed), from a place not read yet */
   {
      unsigned longest = 0, over = 0;
      got = 0;
      lseek(fd, 8 << 20, SEEK_SET);
      t = cpu_features_get_time_usec();
      for (i = 0; i < 1000; i++)
      {
         retro_time_t one = cpu_features_get_time_usec();
         unsigned took;
         got += (long)read(fd, buf, 2352);
         took = (unsigned)((cpu_features_get_time_usec() - one) / 1000);
         if (took > longest)
            longest = took;
         if (took >= 5)
            over++;
         usleep(6667);
      }
      RARCH_LOG("[PS3 Net Server] speed: 1000 reads of 2352 bytes, one every 7 ms: %u ms "
            "(%ld bytes), the longest %u ms, %u took 5 ms or more.\n",
            (unsigned)((cpu_features_get_time_usec() - t) / 1000), got, longest, over);
   }
   got = 0;
   lseek(fd, 12 << 20, SEEK_SET);
   t = cpu_features_get_time_usec();
   for (i = 0; i < 1000; i++)
      got += (long)read(fd, buf, 2352);
   RARCH_LOG("[PS3 Net Server] speed: 1000 reads of 2352 bytes in a row, without a pause: %u ms (%ld bytes).\n",
         (unsigned)((cpu_features_get_time_usec() - t) / 1000), got);
   close(fd);
}
#endif

void retrorsx_net_share_test(void)
{
   char msg[256];
   struct ps3_net_share_probe probe;

   retrorsx_net_share_apply();
   ps3_net_share_probe(&probe);
   if (probe.error != PS3_NET_SHARE_OK)
   {
      net_share_tell_error(probe.error);
      return;
   }
   if (*probe.roms && *probe.psxiso)
      snprintf(msg, sizeof(msg), "PS3 Net Server: connected. Found %s and %s. "
            "Open the share's folder, or add its games to the systems' lists.",
            probe.roms, probe.psxiso);
   else if (*probe.roms || *probe.psxiso)
      snprintf(msg, sizeof(msg), "PS3 Net Server: connected. Found %s. "
            "Open the share's folder, or add its games to the systems' lists.",
            *probe.roms ? probe.roms : probe.psxiso);
   else
      snprintf(msg, sizeof(msg), "PS3 Net Server: connected, but the share has no "
            "ROMS or PSXISO folder (%u files and folders at its top). "
            "Put the games in ROMS/<system>.", probe.entries);
   net_share_tell(msg, false);
#ifdef RETRORSX_NET_SHARE_MEASURE
   net_share_measure();
#endif
}

/* ---- the scan ---- */

/* The share's games go into the system's own list ("Nintendo - Nintendo
 * 64.lpl"), beside the games of the drives, their labels marked
 * "[ps3net] ". Each folder of the share that holds a system's games is
 * scanned by RetroArch's own scan into a list that lasts for the scan
 * ("<system> (ps3net scan 1).lpl": a scan writes only into the playlist
 * folder); when all of a system's are done, their games replace the
 * share's games in the system's list (retrorsx_net_share_mix()). */
#define NET_SHARE_LISTS_MAX   96
#define NET_SHARE_FOLDERS_MAX 8
#define NET_SHARE_SYSTEMS_MAX 96
#define NET_SHARE_SCAN_MARK   " (ps3net scan "
/* The lists of builds before the games went into the systems' own */
#define NET_SHARE_OLD_MARK    " (Network"

struct net_share_system
{
   char *list;       /* the system's list */
   char *source;     /* its template, for a system that has no list yet */
   unsigned first;   /* its scans: path[first] ... */
   unsigned count;   /* 0: no folder on the share; its games there go */
};

struct net_share_scan
{
   unsigned count;
   unsigned done;
   unsigned broken;        /* scans during which the connection failed */
   unsigned systems;
   unsigned long errors;   /* the library's count before the next scan */
   char *path[NET_SHARE_LISTS_MAX];   /* a scan's list */
   bool ok[NET_SHARE_LISTS_MAX];      /* it ran with the server there */
   struct net_share_system system[NET_SHARE_SYSTEMS_MAX];
};

static bool net_share_scan_running;

/* One folder's scan ended. RetroArch's scan takes a folder that failed
 * to open for an empty one: a scan during which the server was lost
 * says nothing about the folder, and its system's list stays as it is. */
static void net_share_scan_item(const char *name,
      enum task_dbscan_outcome outcome, const task_dbscan_result_t *res,
      void *user_data)
{
   struct net_share_scan *scan = (struct net_share_scan*)user_data;
   unsigned long errors        = ps3_net_share_errors();
   unsigned i                  = scan->done;

   if (i >= scan->count)
      return;
   scan->done++;
   scan->ok[i] = errors == scan->errors;
   if (!scan->ok[i])
   {
      scan->broken++;
      RARCH_WARN("[PS3 Net Server] %s: the scan did not finish.\n", name);
   }
   scan->errors = errors;
}

static void net_share_scan_free(struct net_share_scan *scan)
{
   unsigned i;
   for (i = 0; i < scan->count; i++)
   {
      if (scan->path[i])
         filestream_delete(scan->path[i]);
      free(scan->path[i]);
   }
   for (i = 0; i < scan->systems; i++)
   {
      free(scan->system[i].list);
      free(scan->system[i].source);
   }
   free(scan);
   net_share_scan_running = false;
}

static char *net_share_read(const char *path)
{
   void *buf   = NULL;
   int64_t len = 0;
   /* (the text ends with a 0: filestream_read_file() adds one) */
   return filestream_read_file(path, &buf, &len) ? (char*)buf : NULL;
}

/* A system's scans are done: the share's games in its list become the
 * ones found. False when the list is left as it was: a scan did not
 * run, or lost the server. *games: the share's games now in the list. */
static bool net_share_scan_put(struct net_share_scan *scan,
      const struct net_share_system *sys, bool whole, unsigned *games)
{
   char *text[NET_SHARE_FOLDERS_MAX + 1];
   char *main_text = NULL;
   char *mixed     = NULL;
   bool made       = false;
   bool ret        = false;
   unsigned i;

   *games = 0;
   /* A system with no folder on the share loses its games there only
    * when the whole scan ran: its folder was looked for and is gone */
   if (!sys->count && !whole)
      return false;
   for (i = 0; i < sys->count; i++)
      if (sys->first + i >= scan->done || !scan->ok[sys->first + i])
         return false;
   for (i = 0; i < sys->count; i++)
      text[i] = net_share_read(scan->path[sys->first + i]);

   if (!(main_text = net_share_read(sys->list)) && sys->count)
   {
      /* No list yet: the one a drive's games would get */
      made      = ps3_playlist_seed_absent(sys->source, sys->list);
      main_text = made ? net_share_read(sys->list) : NULL;
   }
   if (main_text)
   {
      mixed = retrorsx_net_share_mix(main_text, (const char *const*)text,
            sys->count, path_basename(sys->list), 0, games);
      if (mixed)
      {
         ret = true;
         if (made && !*games)
            filestream_delete(sys->list);   /* no games, no list */
         else if (!string_is_equal(mixed, main_text))
            ret = filestream_write_file_atomic(sys->list, mixed, strlen(mixed));
      }
      else if (made)
         filestream_delete(sys->list);
   }
   free(mixed);
   free(main_text);
   for (i = 0; i < sys->count; i++)
      free(text[i]);
   return ret;
}

/* Deletes the lists of the playlist folder whose name has mark in it
 * and ends with ")": the lists of a scan, or of an older build */
static void net_share_delete_lists(const char *lists, const char *mark)
{
   size_t i;
   struct string_list *all = dir_list_new(lists, "lpl", false, false, false, false);
   for (i = 0; all && i < all->size; i++)
   {
      const char *name = path_basename(all->elems[i].data);
      size_t len       = strlen(name);
      if (     strstr(name, mark)
            && len > 5
            && name[len - 5] == ')')
         filestream_delete(all->elems[i].data);
   }
   if (all)
      string_list_free(all);
}

static void net_share_scan_done(const task_dbscan_chain_result_t *res,
      void *user_data)
{
   char msg[256];
   struct net_share_scan *scan   = (struct net_share_scan*)user_data;
   struct menu_state *menu_st    = menu_state_get_ptr();
   bool stopped                  = res && res->cancelled;
   bool whole                    = !stopped && !scan->broken
      && scan->done == scan->count;
   unsigned lists                = 0;
   unsigned total                = 0;
   unsigned kept                 = 0;
   unsigned i;

   for (i = 0; i < scan->systems; i++)
   {
      unsigned games = 0;
      if (net_share_scan_put(scan, &scan->system[i], whole, &games))
      {
         total += games;
         if (games)
            lists++;
      }
      else if (scan->system[i].count)
         kept++;
   }
   /* The "(Network)" lists of the builds before this: their games are in
    * the systems' own lists now */
   if (whole)
      net_share_delete_lists(config_get_ptr()->paths.directory_playlist,
            NET_SHARE_OLD_MARK);

   if (scan->broken)
   {
      enum ps3_net_share_error e = ps3_net_share_last_error();
      snprintf(msg, sizeof(msg), "PS3 Net Server: the connection failed during the scan. "
            "%u of %u game lists are as they were%s",
            kept, scan->systems,
            e == PS3_NET_SHARE_LOST ? ". Is webMAN using the same server?" : ".");
      net_share_tell(msg, true);
   }
   else if (stopped)
      net_share_tell("PS3 Net Server: the scan was stopped.", false);
   else if (total)
   {
      snprintf(msg, sizeof(msg), "PS3 Net Server: %u %s in %u game %s, marked "
            RETRORSX_NET_SHARE_LABEL_MARK "in the lists of their systems.",
            total, total == 1 ? "game" : "games",
            lists, lists == 1 ? "list" : "lists");
      net_share_tell(msg, false);
   }
   else
      net_share_tell("PS3 Net Server: no games were found in the share's folders.", false);
   /* (the scan's own lists go with it) */
   net_share_scan_free(scan);
   if (menu_st->driver_ctx && menu_st->driver_ctx->environ_cb)
      menu_st->driver_ctx->environ_cb(MENU_ENVIRON_RESET_HORIZONTAL_LIST,
            NULL, menu_st->userdata);
}

/* Adds the scan of one folder of the share: a list made of the system's
 * template, with the folder for the template's. False when it could not
 * be. */
static bool net_share_scan_add(struct net_share_scan *scan,
      task_dbscan_item_t *items, const char *lists, const char *system,
      unsigned number, const char *template_text, size_t template_len,
      const char *template_folder, const char *folder)
{
   char name[NAME_MAX_LENGTH + 32];
   char path[PATH_MAX_LENGTH];
   unsigned i = scan->count;
   char *text;
   bool ok;

   if (i >= NET_SHARE_LISTS_MAX)
      return false;
   snprintf(name, sizeof(name), "%s" NET_SHARE_SCAN_MARK "%u)", system, number);
   fill_pathname_join(path, lists, name, sizeof(path));
   strlcat(path, ".lpl", sizeof(path));
   text = string_replace_substring(template_text, template_len,
         template_folder, strlen(template_folder), folder, strlen(folder));
   ok   = text && filestream_write_file_atomic(path, text, strlen(text));
   free(text);
   if (!ok)
      return false;
   if (     !(scan->path[i] = strdup(path))
         || !(items[i].arg  = strdup(name)))
   {
      filestream_delete(path);
      free(scan->path[i]);
      scan->path[i] = NULL;
      return false;
   }
   items[i].kind = TASK_DBSCAN_ITEM_REFRESH;
   scan->count++;
   return true;
}

/* Adds to found the folders among the entries of a listing (full paths)
 * that are named name, or, with name NULL, that hold the games of the
 * system whose folder is system_folder. The paths are the server's own
 * spelling. */
static void net_share_scan_match(const struct string_list *entries,
      const char *system_folder, const char *name,
      const char **found, unsigned *count)
{
   size_t i;
   for (i = 0; entries && i < entries->size && *count < NET_SHARE_FOLDERS_MAX; i++)
   {
      const char *base = path_basename(entries->elems[i].data);
      if (entries->elems[i].attr.i != RARCH_DIRECTORY)
         continue;
      if (name ? retrorsx_net_share_same(name, base)
               : retrorsx_net_share_folder_is(system_folder, base))
         found[(*count)++] = entries->elems[i].data;
   }
}

/* One system: every folder of the share that holds its games (its
 * folder of a USB drive in any case, webMAN MOD's names for it, and
 * also, a folder outside ROMS or NULL: the share's PSXISO for
 * PlayStation) gets a scan. from is the template's "@ROMS@/<folder>",
 * roms the listing of the share's ROMS, or NULL. A system with no
 * folder is noted too when its list has games of the share: they go. */
static void net_share_scan_system(struct net_share_scan *scan,
      task_dbscan_item_t *items, const char *lists, const char *system,
      const char *template_path, const char *template_text,
      size_t template_len, const char *from,
      const struct string_list *roms, const char *also)
{
   char outer_name[64];
   char path[PATH_MAX_LENGTH];
   const char *found[NET_SHARE_FOLDERS_MAX];
   struct string_list *inner[NET_SHARE_FOLDERS_MAX];
   struct net_share_system *sys;
   const char *folder = from + STRLEN_CONST("@ROMS@/");
   const char *slash  = strchr(folder, '/');
   unsigned count     = 0;
   unsigned inners    = 0;
   unsigned i;

   net_share_scan_match(roms, folder, NULL, found, &count);
   if (slash && (size_t)(slash - folder) < sizeof(outer_name))
   {
      /* "ports/doom": the folder doom in a folder ports, each in any case */
      const char *outer[NET_SHARE_FOLDERS_MAX];
      unsigned outers = 0;
      strlcpy(outer_name, folder, (size_t)(slash - folder) + 1);
      net_share_scan_match(roms, NULL, outer_name, outer, &outers);
      for (i = 0; i < outers && count < NET_SHARE_FOLDERS_MAX; i++)
         if ((inner[inners] = dir_list_new(outer[i], NULL, true, true, false, false)))
            net_share_scan_match(inner[inners++], NULL, slash + 1, found, &count);
   }
   if (also && count < NET_SHARE_FOLDERS_MAX)
      found[count++] = also;

   fill_pathname_join(path, lists, system, sizeof(path));
   strlcat(path, ".lpl", sizeof(path));
   if (!count)
   {
      /* Its games of the share, if its list has any, are gone */
      char *text         = net_share_read(path);
      unsigned on_share  = 0;
      unsigned elsewhere = 0;
      if (text)
         retrorsx_net_share_list_games(text, &on_share, &elsewhere);
      free(text);
      if (!on_share)
         goto end;
   }
   if (scan->systems < NET_SHARE_SYSTEMS_MAX)
   {
      sys         = &scan->system[scan->systems];
      sys->list   = strdup(path);
      sys->source = strdup(template_path);
      sys->first  = scan->count;
      sys->count  = 0;
      if (sys->list && sys->source)
      {
         scan->systems++;
         for (i = 0; i < count; i++)
            if (net_share_scan_add(scan, items, lists, system, i + 1,
                  template_text, template_len, from, found[i]))
               sys->count++;
      }
      else
      {
         free(sys->list);
         free(sys->source);
      }
   }
end:
   for (i = 0; i < inners; i++)
      string_list_free(inner[i]);
}

void retrorsx_net_share_scan(void)
{
   char dir[PATH_MAX_LENGTH];
   char folder[PATH_MAX_LENGTH];
   struct ps3_net_share_probe probe;
   struct string_list *templates   = NULL;
   struct string_list *roms        = NULL;
   struct net_share_scan *scan     = NULL;
   task_dbscan_item_t *items       = NULL;
   settings_t *settings            = config_get_ptr();
   const char *lists               = settings->paths.directory_playlist;
   size_t i;

   if (net_share_scan_running || task_dbscan_chain_refuse_start())
      return;
   retrorsx_net_share_apply();
   ps3_net_share_probe(&probe);
   if (probe.error != PS3_NET_SHARE_OK)
   {
      net_share_tell_error(probe.error);
      return;
   }
   if (!*probe.roms && !*probe.psxiso)
   {
      net_share_tell("PS3 Net Server: the share has no ROMS or PSXISO folder.", true);
      return;
   }
   fill_pathname_join(dir, g_defaults.dirs[DEFAULT_DIR_PORT],
         "defaults/playlists", sizeof(dir));
   if (     !(templates = dir_list_new(dir, "lpl", false, false, false, false))
         || !(scan  = (struct net_share_scan*)calloc(1, sizeof(*scan)))
         || !(items = (task_dbscan_item_t*)calloc(NET_SHARE_LISTS_MAX, sizeof(*items)))
         || !path_mkdir(lists))
      goto end;
   /* What a scan that was cut off left, when RetroRSX was closed */
   net_share_delete_lists(lists, NET_SHARE_SCAN_MARK);
   scan->errors = ps3_net_share_errors();
   /* The folders of ROMS, read once: every system's are found among them */
   if (*probe.roms)
   {
      snprintf(folder, sizeof(folder), "%s%s", PS3_NET_SHARE_ROOT_DIR, probe.roms);
      roms = dir_list_new(folder, NULL, true, true, false, false);
   }
   /* webMAN's folder for PlayStation disc images: one more folder of
    * PlayStation */
   folder[0] = '\0';
   if (*probe.psxiso)
      snprintf(folder, sizeof(folder), "%s%s", PS3_NET_SHARE_ROOT_DIR, probe.psxiso);

   for (i = 0; i < templates->size && scan->errors == ps3_net_share_errors(); i++)
   {
      char system[NAME_MAX_LENGTH];
      char from[160];
      void *buf       = NULL;
      int64_t len     = 0;
      const char *at;
      const char *end;

      if (!filestream_read_file(templates->elems[i].data, &buf, &len))
         continue;
      /* "@ROMS@/<folder>": the system's folder on a drive, and on the share */
      if (     (at = strstr((const char*)buf, "@ROMS@/"))
            && (end = strchr(at, '"'))
            && (size_t)(end - at) < sizeof(from))
      {
         strlcpy(from, at, (size_t)(end - at) + 1);
         fill_pathname(system, path_basename(templates->elems[i].data), "", sizeof(system));
         net_share_scan_system(scan, items, lists, system,
               templates->elems[i].data, (const char*)buf, (size_t)len, from, roms,
               (*folder && string_is_equal(system, "Sony - PlayStation")) ? folder : NULL);
      }
      free(buf);
   }

   if (scan->errors != ps3_net_share_errors())
      net_share_tell_error(ps3_net_share_last_error());
   else if (!scan->count && !scan->systems)
      net_share_tell("PS3 Net Server: none of the systems' folders are in the share. "
            "They are named as on a USB drive or as for webMAN MOD, "
            "for example ROMS/snes or ROMS/SNES.", false);
   else if (!scan->count)
   {
      /* No folder is left, and lists still have games of the share */
      task_dbscan_chain_result_t none;
      memset(&none, 0, sizeof(none));
      net_share_scan_running = true;
      free(items);
      string_list_free(templates);
      if (roms)
         string_list_free(roms);
      net_share_scan_done(&none, scan);
      return;
   }
   else
   {
      unsigned count          = scan->count;
      net_share_scan_running  = true;
      /* The chain owns the items from here, and the callbacks the scan */
      if (task_push_dbscan_chain(items, count, net_share_scan_item,
            net_share_scan_done, scan))
      {
         string_list_free(templates);
         if (roms)
            string_list_free(roms);
         return;
      }
      items                  = NULL;
      net_share_scan_running = false;
      net_share_tell("PS3 Net Server: the scan could not start.", true);
   }

end:
   if (items && scan)
      for (i = 0; i < scan->count; i++)
         free(items[i].arg);
   free(items);
   if (scan)
      net_share_scan_free(scan);   /* with the lists made for it */
   if (templates)
      string_list_free(templates);
   if (roms)
      string_list_free(roms);
}

/* ---- a game of the share in a list ---- */

bool retrorsx_net_share_on_share(const char *path)
{
   return retrorsx_net_share_path_is(path) != 0;
}

const char *retrorsx_net_share_label(const char *label)
{
   return retrorsx_net_share_plain_label(label);
}

bool retrorsx_net_share_can_start(const char *path)
{
   if (!retrorsx_net_share_path_is(path))
      return true;
   retrorsx_net_share_apply();
   if (!ps3_net_share_enabled())
   {
      net_share_tell_error(PS3_NET_SHARE_NOT_SET);
      return false;
   }
   /* The user's own action: a server that was down is tried again */
   ps3_net_share_wake();
   if (path_is_valid(path))
      return true;
   {
      /* A game in an archive is "file.zip#game" */
      char file[PATH_MAX_LENGTH];
      char *hash;
      strlcpy(file, path, sizeof(file));
      if ((hash = strrchr(file, '#')))
      {
         *hash = '\0';
         if (path_is_valid(file))
            return true;
      }
   }
   if (ps3_net_share_error_age() < 5000)
      net_share_tell_error(ps3_net_share_last_error());
   else
      net_share_tell("PS3 Net Server: the game is no longer on the share. "
            "Run Add Games From the PS3 Net Server again.", true);
   return false;
}
