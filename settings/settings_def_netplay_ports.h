/* Single-source definitions: netplay port group.
 * Grammar identical to settings_def_video_sync.h plus S_FLOAT and
 * the _NS no-sublabel variants; the descriptor argument span
 * matches SDESC_<kind>_ROW; row order is menu display order;
 * h2json.py parses these rows for the Crowdin source upload. */

/* RetroRSX: games from a PS3 Net Server share (retrorsx/net_share.c). Descriptor
 * and configuration rows are #ifdef HAVE_PS3_NET_SHARE; the string tables always
 * carry these rows via the strings pass. */
#if defined(HAVE_PS3_NET_SHARE) || defined(SETTINGS_DEF_STRINGS_PASS)
S_ACTION(PS3NET_LIST,
      "ps3net_list",
      "PS3 Net Server",
      "Play games from a computer on your home network.")
S_ACTION(PS3NET_BROWSE,
      "ps3net_browse",
      "Open the Share's Folder",
      "Browse the games on the server and start one. The same folder as /ps3net:/ in Load Content.")
S_ACTION(PS3NET_HELP,
      "ps3net_help",
      "How to Use the PS3 Net Server",
      "1. On your computer, start ps3netsrv with a folder that holds ROMS and PSXISO. 2. Enter the computer's address below. 3. Run the connection test. 4. Open /ps3net:/ in Load Content, or add the games to the lists. Home network only: the server has no password.")
/* A string's configuration.c row is literal, in populate_settings_array(). */
#ifndef SETTINGS_DEF_CONFIG_PASS
S_STRING(ps3net_server, PS3NET_SERVER,
      "ps3net_server",
      "", SD_FLAG_ALLOW_INPUT, 0, NULL, NULL, setting_generic_action_start_default, NULL, NULL, NULL, ST_UI_TYPE_STRING_LINE_EDIT,
      "PS3 Net Server Address",
      "The computer that runs ps3netsrv: its IP address or name, for example 192.168.1.20. The address alone, without a port or a folder. Its games then appear in Load Content as /ps3net:/.")
#endif
S_UINT_EX(ps3net_port, PS3NET_PORT,
      "ps3net_port",
      DEFAULT_PS3NET_PORT, SD_FLAG_ALLOW_INPUT, SDESC_RANGE_MINMAX, 0, 1, 65535, 1, 0, setting_action_ok_uint, NULL, NULL, NULL, NULL, NULL, 0,
      "PS3 Net Server Port",
      "The server's port: 38008 unless you changed it in ps3netsrv.")
S_UINT_EX(ps3net_timeout, PS3NET_TIMEOUT,
      "ps3net_timeout",
      DEFAULT_PS3NET_TIMEOUT, SD_FLAG_NONE, SDESC_RANGE_MINMAX, 0, 1, 10, 1, 0, setting_action_ok_uint, NULL, NULL, NULL, NULL, NULL, 0,
      "PS3 Net Server Timeout",
      "Seconds to wait for the server each time. The menu and a game stand still while they wait. 3 is right for most networks.")
S_ACTION(PS3NET_TEST,
      "ps3net_test",
      "Test PS3 Net Server Connection",
      "Connect to the server now. Shows what its share holds, or why it cannot be reached.")
S_ACTION(PS3NET_SCAN,
      "ps3net_scan",
      "Add Games From the PS3 Net Server",
      "Adds the share's games to each system's list, marked [ps3net]. Looks in the share's ROMS folders and in PSXISO; the folders are named as on a USB drive or as for webMAN MOD: ROMS/snes or ROMS/SNES. Run it again after adding or removing games.")
#endif
/* Descriptor and configuration rows are #if defined(HAVE_NETWORKING); the string
 * tables always carry this row via the strings pass. */
#if defined(HAVE_NETWORKING) || defined(SETTINGS_DEF_STRINGS_PASS)
/* config key "netplay_ip_port" differs from the label string; the
 * configuration.c row stays literal for this setting. */
#ifndef SETTINGS_DEF_CONFIG_PASS
S_UINT_EX(netplay_port, NETPLAY_TCP_UDP_PORT,
      "netplay_tcp_udp_port",
      RARCH_DEFAULT_PORT, SD_FLAG_ALLOW_INPUT | SD_FLAG_ADVANCED, SDESC_RANGE_MINMAX, 0, 0, 65535, 1, 0, setting_action_ok_uint, NULL, NULL, NULL, NULL, NULL, 0,
      "Netplay TCP Port",
      "The port of the host IP address. Can be either a TCP or UDP port.")
#endif
#endif
/* Descriptor and configuration rows are #if defined(HAVE_NETWORKING); the string
 * tables always carry this row via the strings pass. */
#if defined(HAVE_NETWORKING) || defined(SETTINGS_DEF_STRINGS_PASS)
S_UINT_EX(netplay_max_connections, NETPLAY_MAX_CONNECTIONS,
      "netplay_max_connections",
      DEFAULT_NETPLAY_MAX_CONNECTIONS, SD_FLAG_NONE, SDESC_RANGE_MINMAX, 0, 1, 31, 1, 1, setting_action_ok_uint, NULL, NULL, NULL, NULL, NULL, ST_UI_TYPE_UINT_SPINBOX,
      "Max Simultaneous Connections",
      "The maximum number of active connections that the host will accept before refusing new ones.")
#endif
/* Descriptor and configuration rows are #if defined(HAVE_NETWORKING); the string
 * tables always carry this row via the strings pass. */
#if defined(HAVE_NETWORKING) || defined(SETTINGS_DEF_STRINGS_PASS)
S_UINT_EX(netplay_max_ping, NETPLAY_MAX_PING,
      "netplay_max_ping",
      DEFAULT_NETPLAY_MAX_PING, SD_FLAG_NONE, SDESC_RANGE_MINMAX, 0, 0, 500, 10, 0, NULL, NULL, NULL, NULL, NULL, NULL, ST_UI_TYPE_UINT_SPINBOX,
      "Ping Limiter",
      "The maximum connection latency (ping) that the host will accept. Set it to 0 for no limit.")
#endif
