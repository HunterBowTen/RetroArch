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
            strlcpy(msg, "PS3 Net Server: no address is set.", len);
         break;
      case PS3_NET_SHARE_NO_NETWORK:
         strlcpy(msg, "PS3 Net Server: the network is not connected.", len);
         break;
      case PS3_NET_SHARE_BAD_ADDRESS:
         snprintf(msg, len, "PS3 Net Server: no computer named %.80s was found.", host);
         break;
      case PS3_NET_SHARE_UNREACHABLE:
         snprintf(msg, len, "PS3 Net Server: %.80s does not answer.", host);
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

const char *retrorsx_net_share_why(const char *path, char *s, size_t len)
{
   static const size_t root = STRLEN_CONST(PS3_NET_SHARE_ROOT);
   if (!path || strncmp(path, PS3_NET_SHARE_ROOT, root)
         || (path[root] != '\0' && path[root] != '/'))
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
      snprintf(msg, sizeof(msg), "PS3 Net Server: connected. Found %s and %s.",
            probe.roms, probe.psxiso);
   else if (*probe.roms || *probe.psxiso)
      snprintf(msg, sizeof(msg), "PS3 Net Server: connected. Found %s.",
            *probe.roms ? probe.roms : probe.psxiso);
   else
      snprintf(msg, sizeof(msg), "PS3 Net Server: connected, but the share has no "
            "ROMS or PSXISO folder (%u files and folders at its top).", probe.entries);
   net_share_tell(msg, false);
#ifdef RETRORSX_NET_SHARE_MEASURE
   net_share_measure();
#endif
}

/* ---- the scan ---- */

#define NET_SHARE_LISTS_MAX 96

struct net_share_scan
{
   unsigned count;
   unsigned done;
   unsigned filled;        /* lists that hold games now */
   unsigned broken;        /* lists put back: the connection failed */
   unsigned long errors;   /* the library's count before the next list */
   char *path[NET_SHARE_LISTS_MAX];   /* the list's file */
   bool had[NET_SHARE_LISTS_MAX];     /* it was there before the scan */
};

static bool net_share_scan_running;

static void net_share_keep_path(char *s, size_t len, const char *list)
{
   strlcpy(s, list, len);
   strlcat(s, ".keep", len);
}

/* Whether a list's file has no games in it */
static bool net_share_list_empty(const char *path)
{
   void *buf      = NULL;
   int64_t len    = 0;
   const char *at;
   bool empty     = true;

   if (!filestream_read_file(path, &buf, &len))
      return true;
   if (     (at = strstr((const char*)buf, "\"items\""))
         && (at = strchr(at, '[')))
   {
      for (at++; *at == ' ' || *at == '\t' || *at == '\r' || *at == '\n'; at++);
      empty = *at == ']';
   }
   free(buf);
   return empty;
}

static bool net_share_copy(const char *from, const char *to)
{
   void *buf   = NULL;
   int64_t len = 0;
   bool ret;
   if (!filestream_read_file(from, &buf, &len))
      return false;
   ret = filestream_write_file_atomic(to, buf, len);
   free(buf);
   return ret;
}

/* One list's scan ended. RetroArch's scan takes a folder that failed to
 * open for an empty one, and a refresh drops the games it cannot find:
 * after a scan during which the server was lost, the list is put back as
 * it was. */
static void net_share_scan_item(const char *name,
      enum task_dbscan_outcome outcome, const task_dbscan_result_t *res,
      void *user_data)
{
   char keep[PATH_MAX_LENGTH];
   struct net_share_scan *scan = (struct net_share_scan*)user_data;
   unsigned long errors        = ps3_net_share_errors();
   unsigned i                  = scan->done;

   if (i >= scan->count)
      return;
   scan->done++;
   net_share_keep_path(keep, sizeof(keep), scan->path[i]);
   if (errors != scan->errors)
   {
      scan->broken++;
      filestream_delete(scan->path[i]);
      if (scan->had[i])
         filestream_rename(keep, scan->path[i]);
      RARCH_WARN("[PS3 Net Server] %s: the scan did not finish, the list is as it was.\n", name);
   }
   else
   {
      filestream_delete(keep);
      /* The menu shows only systems with games. A scan that found none of
       * the system's files in a folder the server did list ends as failed
       * (two systems can share a folder): no games, no list. */
      if (outcome != TASK_DBSCAN_RAN || net_share_list_empty(scan->path[i]))
         filestream_delete(scan->path[i]);
      else
         scan->filled++;
   }
   scan->errors = errors;
}

static void net_share_scan_free(struct net_share_scan *scan)
{
   unsigned i;
   for (i = 0; i < scan->count; i++)
      free(scan->path[i]);
   free(scan);
   net_share_scan_running = false;
}

static void net_share_scan_done(const task_dbscan_chain_result_t *res,
      void *user_data)
{
   char msg[256];
   char keep[PATH_MAX_LENGTH];
   struct net_share_scan *scan   = (struct net_share_scan*)user_data;
   struct menu_state *menu_st    = menu_state_get_ptr();
   unsigned i;

   /* Lists a cancelled run never came to */
   for (i = scan->done; i < scan->count; i++)
   {
      net_share_keep_path(keep, sizeof(keep), scan->path[i]);
      if (scan->had[i])
         filestream_delete(keep);
      else
         filestream_delete(scan->path[i]);
   }
   if (scan->broken)
   {
      enum ps3_net_share_error e = ps3_net_share_last_error();
      snprintf(msg, sizeof(msg), "PS3 Net Server: the connection failed during the scan. "
            "%u of %u game lists are as they were%s",
            scan->broken, scan->count,
            e == PS3_NET_SHARE_LOST ? ". Is webMAN using the same server?" : ".");
      net_share_tell(msg, true);
   }
   else if (res && res->cancelled)
      net_share_tell("PS3 Net Server: the scan was stopped.", false);
   else if (scan->filled)
   {
      snprintf(msg, sizeof(msg), "PS3 Net Server: %u game %s.", scan->filled,
            scan->filled == 1 ? "list" : "lists");
      net_share_tell(msg, false);
   }
   else
      net_share_tell("PS3 Net Server: no games were found in the share's folders.", false);
   if (menu_st->driver_ctx && menu_st->driver_ctx->environ_cb)
      menu_st->driver_ctx->environ_cb(MENU_ENVIRON_RESET_HORIZONTAL_LIST,
            NULL, menu_st->userdata);
   net_share_scan_free(scan);
}

/* Adds the list "<system><mark>.lpl" for the share's folder, made of the
 * system's template when the user has none. False when it could not be. */
static bool net_share_scan_add(struct net_share_scan *scan,
      task_dbscan_item_t *items, const char *lists, const char *system,
      const char *mark, const char *template_text, size_t template_len,
      const char *template_folder, const char *folder)
{
   char name[NAME_MAX_LENGTH];
   char path[PATH_MAX_LENGTH];
   char keep[PATH_MAX_LENGTH];
   unsigned i = scan->count;

   if (i >= NET_SHARE_LISTS_MAX)
      return false;
   snprintf(name, sizeof(name), "%s%s", system, mark);
   fill_pathname_join(path, lists, name, sizeof(path));
   strlcat(path, ".lpl", sizeof(path));
   net_share_keep_path(keep, sizeof(keep), path);
   scan->had[i] = path_is_valid(path);
   if (scan->had[i])
   {
      if (!net_share_copy(path, keep))
         return false;
   }
   else
   {
      char *text = string_replace_substring(template_text, template_len,
            template_folder, strlen(template_folder), folder, strlen(folder));
      bool ok    = text && filestream_write_file_atomic(path, text, strlen(text));
      free(text);
      if (!ok)
         return false;
   }
   if (     !(scan->path[i] = strdup(path))
         || !(items[i].arg  = strdup(name)))
   {
      free(scan->path[i]);
      return false;
   }
   items[i].kind = TASK_DBSCAN_ITEM_REFRESH;
   scan->count++;
   return true;
}

void retrorsx_net_share_scan(void)
{
   char dir[PATH_MAX_LENGTH];
   char folder[PATH_MAX_LENGTH];
   struct ps3_net_share_probe probe;
   struct string_list *templates   = NULL;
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
   scan->errors = ps3_net_share_errors();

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
         if (*probe.roms)
         {
            snprintf(folder, sizeof(folder), "%s%s%s", PS3_NET_SHARE_ROOT_DIR,
                  probe.roms, from + STRLEN_CONST("@ROMS@"));
            if (path_is_directory(folder))
               net_share_scan_add(scan, items, lists, system,
                     RETRORSX_NET_SHARE_LIST_MARK ")", (const char*)buf,
                     (size_t)len, from, folder);
         }
         /* webMAN's folder for PlayStation disc images, in a list of its own */
         if (*probe.psxiso && string_is_equal(system, "Sony - PlayStation"))
         {
            snprintf(folder, sizeof(folder), "%s%s", PS3_NET_SHARE_ROOT_DIR, probe.psxiso);
            net_share_scan_add(scan, items, lists, system,
                  RETRORSX_NET_SHARE_LIST_MARK " PSXISO)", (const char*)buf,
                  (size_t)len, from, folder);
         }
      }
      free(buf);
   }

   if (scan->errors != ps3_net_share_errors())
      net_share_tell_error(ps3_net_share_last_error());
   else if (!scan->count)
      net_share_tell("PS3 Net Server: none of the systems' folders are in the share. "
            "They are named as on a USB drive, for example ROMS/snes.", false);
   else
   {
      unsigned count          = scan->count;
      net_share_scan_running  = true;
      /* The chain owns the items from here, and the callbacks the scan */
      if (task_push_dbscan_chain(items, count, net_share_scan_item,
            net_share_scan_done, scan))
      {
         string_list_free(templates);
         return;
      }
      items                  = NULL;
      net_share_scan_running = false;
      net_share_tell("PS3 Net Server: the scan could not start.", true);
   }

   /* Nothing was scanned: the lists made above go, the kept ones stay */
   scan->done = 0;
   for (i = 0; i < scan->count; i++)
   {
      net_share_keep_path(dir, sizeof(dir), scan->path[i]);
      if (scan->had[i])
         filestream_delete(dir);
      else
         filestream_delete(scan->path[i]);
   }
end:
   if (items && scan)
      for (i = 0; i < scan->count; i++)
         free(items[i].arg);
   free(items);
   if (scan)
      net_share_scan_free(scan);
   if (templates)
      string_list_free(templates);
}

size_t retrorsx_net_share_system_name(char *name, size_t len)
{
   char *mark = strstr(name, RETRORSX_NET_SHARE_LIST_MARK);
   if (mark && mark > name && name[len ? len - 1 : 0] == ')')
   {
      *mark = '\0';
      return (size_t)(mark - name);
   }
   return len;
}
