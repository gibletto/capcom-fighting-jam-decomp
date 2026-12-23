// MiSTer_CFJ: Main_MiSTer with a loop that runs the ARM build of Capcom
// Fighting Jam under the user's Pinedra core, loaded as "CFJ Pinedra" (an
// .mgl's setname). It keeps the OSD and the pads (passed to the game through
// shared memory) and goes back to the menu core when the game ends.

#include <errno.h>
#include <fcntl.h>
#include <linux/kd.h>
#include <sched.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "cfg.h"
#include "file_io.h"
#include "fpga_io.h"
#include "frame_timer.h"
#include "input.h"
#include "menu.h"
#include "offload.h"
#include "osd.h"
#include "user_io.h"
#include "video.h"
#include "support.h"
#include "cfj_joy_shm.h"

const char *version = "$VER:" VDATE;

volatile sig_atomic_t g_child_pid = -1;
void cfj_release_console();

namespace {

constexpr const char *kCoreName = "CFJ Pinedra";
constexpr const char *kHome     = "/media/fat/games/cfj";
constexpr const char *kGame     = "/media/fat/games/cfj/cfj-pinedra";
constexpr const char *kTestRun  = "/tmp/cfj-test-program";   // not /tmp/cfj-run, the device lock's marker
constexpr const char *kLogDir   = "/media/fat/games/cfj/logs";
constexpr const char *kLog      = "/media/fat/games/cfj/logs/wrapper.log";
constexpr const char *kRunLog   = "/media/fat/games/cfj/logs/last-run.log";
constexpr const char *kPrevLog  = "/media/fat/games/cfj/logs/prev-run.log";   // the run before
constexpr const char *kConfig   = "/media/fat/games/cfj/cfj.cfg";

FILE *g_log;
const char *g_mode;     // --arcade, --us, --jp or --eu: the .mgl's <file path="us"> and so on; else cfj.cfg's version
CfjJoyShm *g_joy;
volatile sig_atomic_t g_signal;
int g_vt_fd = -1;

void logf(const char *fmt, ...)
{
	if (!g_log) return;
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	fprintf(g_log, "[%ld.%03ld] ", (long)ts.tv_sec, ts.tv_nsec / 1000000);
	va_list ap;
	va_start(ap, fmt);
	vfprintf(g_log, fmt, ap);
	va_end(ap);
	fputc('\n', g_log);
	fflush(g_log);
}

// cfj.cfg's "log = off" (or 0): no logs written, the old ones left as they are. Its last such line counts, and a
// commented one not at all
bool logs_off()
{
	bool off = false;
	FILE *f = fopen(kConfig, "re");
	if (!f) return false;
	char line[256];
	while (fgets(line, sizeof(line), f))
	{
		char k[8], v[8];
		if (sscanf(line, " %7[a-z_] = %7[a-z0-9]", k, v) == 2 && !strcmp(k, "log"))
			off = !strcmp(v, "off") || !strcmp(v, "0");
	}
	fclose(f);
	return off;
}

void on_signal(int sig)
{
	g_signal = sig;
	pid_t child = (pid_t)g_child_pid;
	if (child > 0) kill(child, SIGTERM);
}

// keep fbcon from drawing over the picture
void acquire_console()
{
	int fd = open("/dev/tty0", O_RDWR | O_NOCTTY | O_CLOEXEC);
	if (fd < 0) return;
	int mode;
	if (ioctl(fd, KDGETMODE, &mode))
	{
		logf("KDGETMODE failed: %s", strerror(errno));
		close(fd);
		return;
	}
	// A VT already in graphics mode belongs to the program that set it.
	if (mode != KD_TEXT)
	{
		close(fd);
		return;
	}
	if (ioctl(fd, KDSETMODE, KD_GRAPHICS))
	{
		logf("KD_GRAPHICS failed: %s", strerror(errno));
		close(fd);
		return;
	}
	g_vt_fd = fd;
}

void joy_open()
{
	int fd = open(CFJ_JOY_SHM_PATH, O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
	if (fd < 0) return;
	if (ftruncate(fd, sizeof(CfjJoyShm)) == 0)
	{
		void *p = mmap(nullptr, sizeof(CfjJoyShm), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
		if (p != MAP_FAILED) g_joy = (CfjJoyShm *)p;
	}
	close(fd);
	if (!g_joy) return;
	memset(g_joy, 0, sizeof(*g_joy));
	g_joy->magic = CFJ_JOY_SHM_MAGIC;
	g_joy->version = CFJ_JOY_SHM_VERSION;
}

// The OSD asks for the PS2 pad's buttons (bits 4-16, cfj_joy_shm.h) in place of the core's names (A B X Y L R
// Select Start L2 R2 L3 R3): Main_MiSTer's override, as an MRA's <buttons names>. A pad not defined yet takes them
// from its menu map as the buttons in the same places: B A Y X (bottom, right, left, top) as Cross Circle Square
// Triangle, L and R as L1 and R1, Select and Start. The maps have their own name.
char g_buttons[]  = "Cross,Circle,Square,Triangle,L1,R1,L2,R2,Select,Start,L3,R3,Menu";
char g_defaults[] = "B,A,Y,X,L,R,,,Select,Start,,,";
constexpr const char *kMapName = "CFJ Buttons";

// Pinedra Collection's "no start animation" (pinedra/settings/all.cfg), as its settings.sh gives its games. The
// CRT's visible area is the driver's own: the OSD's Video page, or PND_SAFE in the game's env.txt.
void pinedra_settings()
{
	bool splash = true;
	FILE *f = fopen("/media/fat/pinedra/settings/all.cfg", "re");
	if (f)
	{
		char line[128];
		while (fgets(line, sizeof(line), f))
			if (!strncmp(line, "splash=0", 8)) splash = false;
		fclose(f);
	}
	// MiSTer's main restarts itself with its environment as each core loads, so what an earlier version set here
	// is cleared, or it would last until a reboot
	unsetenv("PND_SAFE");
	unsetenv("CFJ_WINDOW");
	if (!splash) setenv("PND_SPLASH", "0", 1);
	else unsetenv("PND_SPLASH");
	logf("pinedra: logo %d", splash);
}

void joy_close()
{
	if (g_joy) munmap(g_joy, sizeof(CfjJoyShm));
	g_joy = nullptr;
	unlink(CFJ_JOY_SHM_PATH);
}

[[noreturn]] void back_to_menu()
{
	logf("back to menu");
	cfj_release_console();
	joy_close();
	input_switch(0);
	sync();
	if (fpga_load_rbf_no_restart("menu.rbf"))
	{
		logf("menu.rbf failed to load");
		reboot(1);
	}
	const char *menu = getFullPath("MiSTer");
	if (g_log) fclose(g_log);
	execl(menu, menu, "menu.rbf", "", nullptr);
	reboot(1);
	for (;;) pause();
}

// msg: up to four lines
[[noreturn]] void fail(const char *msg, unsigned seconds = 5)
{
	logf("error: %s", msg);
	OsdSetTitle("CFJ", 0);
	OsdSetSize(8);
	OsdEnable(0);
	for (int i = 0; i < 8; i++) OsdWrite(i, "", 0, 0);
	OsdWrite(1, " Capcom Fighting Jam", 0, 0);
	char line[64];
	for (int row = 3; *msg && row < 7; row++)
	{
		size_t n = strcspn(msg, "\n");
		snprintf(line, sizeof(line), "%.*s", (int)n, msg);
		OsdWrite(row, line, 0, 0);
		msg += n + (msg[n] == '\n');
	}
	OsdUpdate();
	sleep(seconds);
	OsdDisable();
	back_to_menu();
}

uint64_t now_ms()
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

// Main's video poll, every 500 ms as user_io_poll runs it: the core's mode read
// and acted on (vsync_adjust, vscale_mode, the filters), and the S-Video and
// composite encoder set for it (vga_mode=svideo or cvbs)
void video_poll()
{
	static uint64_t next;
	static uint32_t width, height;
	uint64_t now = now_ms();
	if (now < next) return;
	next = now + 500;
	video_mode_adjust();
	const VideoInfo &vi = current_video_info;
	if (g_joy) g_joy->video_mhz = vi.vtime ? (uint32_t)(100000000000.0 / vi.vtime) : 0;   // (the game's netplay rate)
	if (vi.width == width && vi.height == height) return;
	width = vi.width;
	height = vi.height;
	logf("video %ux%u%s, %.2f Hz, %.3f MHz, vga_mode %s", vi.width, vi.height, vi.interlaced ? "i" : "",
		vi.vtime ? 100000000.0 / vi.vtime : 0.0, vi.ptime ? vi.ctime * 100.0 / vi.ptime : 0.0,
		cfg.vga_mode[0] ? cfg.vga_mode : "rgb");
}

// The OSD core page's lines of the game's: Pause, its menu (the pad's Menu button does the same), Game settings,
// Netplay and a restart
const char *g_said;          // a message for after the OSD has closed

bool in_session() { return g_joy && g_joy->net_state != CFJ_NET_OFF; }

int menu_act(int, int)
{
	if (!g_joy) g_said = "\n\n The game's menu isn't there";
	else if (in_session()) g_said = "\n\n Not in netplay";
	else
	{
		g_said = nullptr;
		g_joy->menu_asked++;
		logf("menu asked");
	}
	return MENU_EXTRA_CLOSE;
}

int restart_act(int, int)
{
	if (!g_joy) g_said = "\n\n The game can't be restarted";
	else
	{
		g_said = nullptr;
		if (g_joy->net_state == CFJ_NET_CONNECTING) g_joy->net_cancel++;   // (it waits there, not in its frames)
		else g_joy->restart_asked++;
		logf("restart asked");
	}
	return MENU_EXTRA_CLOSE;
}

// The OSD's Pause line: the game held, PAUSED over its picture and no sound, until Resume on the same line
int pause_act(int, int)
{
	if (!g_joy) g_said = "\n\n The game isn't running";
	else if (in_session()) g_said = "\n\n Not in netplay";
	else
	{
		g_said = nullptr;
		g_joy->pause_asked = !g_joy->pause_asked;
		logf(g_joy->pause_asked ? "pause asked" : "resume asked");
	}
	menu_extra[0].label = g_joy && g_joy->pause_asked ? " Resume" : " Pause";
	return MENU_EXTRA_CLOSE;
}

// The Game settings page: cfj.cfg's settings as the game publishes them, each turned by an ask the game carries out
// (the game is cfj.cfg's one writer). Those marked * take effect at the next start, "(new)" until then
const char *const kSetNames[CFJ_SETS] = {
	"Volume", "Always stereo", "Filter", "Sound*", "Rate*", "Vsync*", "VRR*", "Crop*", "Log*"
};
constexpr int kRestartRow = CFJ_SETS + 1;
uint32_t g_set_drawn;

void set_text(int k, int v, char *out, size_t n)
{
	switch (k)
	{
	case CFJ_SET_VOLUME: snprintf(out, n, "%d", v); break;
	case CFJ_SET_FILTER: snprintf(out, n, "%s", v ? "nearest" : "linear"); break;
	case CFJ_SET_RATE: snprintf(out, n, "%d.%02d", v / 100, v % 100); break;
	case CFJ_SET_CROP: if (v) snprintf(out, n, "%d", v); else snprintf(out, n, "off"); break;
	default: snprintf(out, n, "%s", v ? "on" : "off"); break;
	}
}

int settings_rows(char (*line)[32], int max, menu_page_t *pg)
{
	int n = 0;
	g_set_drawn = g_joy ? __atomic_load_n(&g_joy->set_serial, __ATOMIC_ACQUIRE) : 0;
	if (!g_set_drawn || max < kRestartRow + 2)
	{
		snprintf(line[n++], 32, " The game isn't running");
		return n;
	}
	bool fresh = false;
	for (int k = 0; k < CFJ_SETS; k++)
	{
		char v[16];
		bool changed = k >= CFJ_SETS_LATER && g_joy->set_value[k] != g_joy->set_running[k];
		set_text(k, g_joy->set_value[k], v, sizeof(v));
		snprintf(line[n], 32, " %-14s%s%s", kSetNames[k], v, changed ? " (new)" : "");
		pg->pick |= 1u << n++;
		fresh |= changed;
	}
	line[n++][0] = 0;
	snprintf(line[n], 32, " Restart to take the changes");
	if (fresh) pg->pick |= 1u << n;
	else pg->dim |= 1u << n;
	n++;
	snprintf(line[n], 32, " * from the next start");
	pg->dim |= 1u << n++;
	return n;
}

int settings_act(int row, int key)
{
	if (!g_joy) return MENU_EXTRA_PARENT;
	if (row >= 0 && row < CFJ_SETS)
	{
		uint32_t n = g_joy->set_asked;
		g_joy->set_ask[n % CFJ_SET_ASKS].row = (int16_t)row;
		g_joy->set_ask[n % CFJ_SET_ASKS].step = key == MENU_KEY_LEFT ? -1 : 1;
		__atomic_store_n(&g_joy->set_asked, n + 1, __ATOMIC_RELEASE);
		return MENU_EXTRA_STAY;   // (drawn again when the game has it: settings_poll)
	}
	if (row == kRestartRow)
	{
		g_joy->restart_asked++;
		logf("restart asked for the settings");
		return MENU_EXTRA_CLOSE;
	}
	return MENU_EXTRA_STAY;
}

int settings_poll()
{
	uint32_t s = g_joy ? __atomic_load_n(&g_joy->set_serial, __ATOMIC_ACQUIRE) : 0;
	return s != g_set_drawn ? MENU_EXTRA_DRAW : MENU_EXTRA_STAY;
}

// The Netplay page: a session started by starting the game again with --host or --join (those arguments for that
// start only), Leave by starting it again without. While it connects the game says what it does on the page
// (net_text, net_code) and here as a message now and then; Leave then cancels it (net_cancel)
const char *g_net_arg[2];    // the next start's session, or none
int g_net_kind;              // what the running game was asked: 0 none, 1 host, 2 join
bool g_code_entry;           // the page is the code's entry
char g_code[19] = "000000000000000000";
int g_code_at;
uint32_t g_net_drawn, g_net_set_drawn;
char g_join_addr[64];        // cfj.cfg's net_join: a host's address to join
enum { NET_ROW_LOBBY, NET_ROW_HOST, NET_ROW_LAN, NET_ROW_CODE, NET_ROW_ADDR, NET_ROW_DELAY, NET_ROW_LEAVE, NET_ROW_NONE };
int g_net_rows[16];

// the characters of a room code: Crockford's base 32, and for its last (a check character) 0-9 and A-Z
const char kCodeChars[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
const char kCheckChars[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

// cfj.cfg's value of key, its last line that sets it, "" when none
void config_value(const char *key, char *out, size_t n)
{
	out[0] = 0;
	FILE *f = fopen(kConfig, "re");
	if (!f) return;
	char line[256];
	while (fgets(line, sizeof(line), f))
	{
		char k[32], v[64];
		if (sscanf(line, " %31[a-z_] = %63[^ \t\r\n#]", k, v) == 2 && !strcmp(k, key)) snprintf(out, n, "%s", v);
	}
	fclose(f);
}

// the game started again for a session (a, b its arguments) or out of one (none)
int session_start(const char *a, const char *b, int kind)
{
	if (!g_joy) return MENU_EXTRA_STAY;
	g_net_arg[0] = a;
	g_net_arg[1] = b;
	g_net_kind = kind;
	// (Leave is the game's to do: a lobby's match goes back to the lobby)
	if (g_joy->net_state == CFJ_NET_CONNECTING || (!a && in_session())) g_joy->net_cancel++;
	else g_joy->restart_asked++;
	logf("netplay: %s%s%s", a ? a : "leave", b ? " " : "", b ? b : "");
	return MENU_EXTRA_CLOSE;
}

int net_rows(char (*line)[32], int max, menu_page_t *pg)
{
	int n = 0;
	g_net_drawn = g_joy ? __atomic_load_n(&g_joy->net_serial, __ATOMIC_ACQUIRE) : 0;
	g_net_set_drawn = g_joy ? __atomic_load_n(&g_joy->set_serial, __ATOMIC_ACQUIRE) : 0;
	if (!g_joy || max < 12)
	{
		snprintf(line[n++], 32, " The game isn't running");
		return n;
	}
	if (g_code_entry)
	{
		pg->raw = 1;
		snprintf(line[n++], 32, " The host's code:");
		line[n++][0] = 0;
		snprintf(line[n++], 32, "   %.6s-%.6s-%.6s", g_code, g_code + 6, g_code + 12);
		int col = 3 + g_code_at + g_code_at / 6;
		memset(line[n], ' ', col);
		snprintf(line[n] + col, 32 - col, "^");
		n++;
		line[n++][0] = 0;
		snprintf(line[n++], 32, " Up/down: the character");
		snprintf(line[n++], 32, " Left/right: the next one");
		snprintf(line[n++], 32, " Select: join  Back: cancel");
		for (int i = 0; i < n; i++) pg->dim |= 1u << i;
		return n;
	}
	config_value("net_join", g_join_addr, sizeof(g_join_addr));
	auto row = [&](int kind, const char *fmt, const char *v) {
		snprintf(line[n], 32, fmt, v);
		g_net_rows[n] = kind;
		if (kind == NET_ROW_NONE) pg->dim |= 1u << n;
		else pg->pick |= 1u << n;
		n++;
	};
	if (!in_session()) row(NET_ROW_LOBBY, " Play online", "");
	row(NET_ROW_HOST, " Host a game", "");
	row(NET_ROW_LAN, " Join on this network", "");
	row(NET_ROW_CODE, " Join with a code", "");
	if (g_join_addr[0]) row(NET_ROW_ADDR, " Join %.20s", g_join_addr);
	char d[8];
	if (g_joy->net_delay > 0) snprintf(d, sizeof(d), "%d", (int)g_joy->net_delay);
	else snprintf(d, sizeof(d), "auto");
	row(NET_ROW_DELAY, " Input delay    %s", d);
	row(NET_ROW_NONE, "", "");
	switch (g_joy->net_state)
	{
	case CFJ_NET_CONNECTING:
		row(NET_ROW_NONE, " %s", g_net_kind == 1 ? "Hosting: waiting" : g_net_kind == 2 ? "Joining..." : "Connecting...");
		if (g_joy->net_code[0])
		{
			char c[24];
			snprintf(c, sizeof(c), "%.23s", (const char *)g_joy->net_code);
			row(NET_ROW_NONE, " Code %s", c);
		}
		break;
	case CFJ_NET_PLAYING:
	{
		char p[32];
		if (g_joy->net_ping >= 0) snprintf(p, sizeof(p), "Playing, ping %d ms", (int)g_joy->net_ping);
		else snprintf(p, sizeof(p), "Playing");
		row(NET_ROW_NONE, " %s", p);
		break;
	}
	default:
		row(NET_ROW_NONE, " Not in a session", "");
	}
	if (in_session()) row(NET_ROW_LEAVE, " Leave", "");
	return n;
}

int net_act(int row, int key)
{
	if (g_code_entry)
	{
		bool last = g_code_at == 17;
		const char *set = last ? kCheckChars : kCodeChars;
		int len = (int)strlen(set);
		const char *at = strchr(set, g_code[g_code_at]);
		int i = at ? (int)(at - set) : 0;
		switch (key)
		{
		case MENU_KEY_UP: g_code[g_code_at] = set[(i + 1) % len]; break;
		case MENU_KEY_DOWN: g_code[g_code_at] = set[(i + len - 1) % len]; break;
		case MENU_KEY_LEFT: g_code_at = g_code_at > 0 ? g_code_at - 1 : 17; break;
		case MENU_KEY_RIGHT: g_code_at = g_code_at < 17 ? g_code_at + 1 : 0; break;
		case MENU_KEY_BACK: g_code_entry = false; break;
		case MENU_KEY_SELECT:
		{
			static char code[24];
			snprintf(code, sizeof(code), "%.6s-%.6s-%.6s", g_code, g_code + 6, g_code + 12);
			g_code_entry = false;
			return session_start("--join", code, 2);
		}
		}
		return MENU_EXTRA_DRAW;
	}
	if (row < 0 || row >= 16 || !g_joy) return MENU_EXTRA_STAY;
	switch (g_net_rows[row])
	{
	case NET_ROW_LOBBY:
		if (key != MENU_KEY_SELECT) return MENU_EXTRA_STAY;
		g_joy->lobby_asked++;
		logf("lobby asked");
		return MENU_EXTRA_CLOSE;
	case NET_ROW_HOST: return key == MENU_KEY_SELECT ? session_start("--host", nullptr, 1) : MENU_EXTRA_STAY;
	case NET_ROW_LAN: return key == MENU_KEY_SELECT ? session_start("--join", "lan", 2) : MENU_EXTRA_STAY;
	case NET_ROW_ADDR:
	{
		static char addr[64];
		snprintf(addr, sizeof(addr), "%s", g_join_addr);
		return key == MENU_KEY_SELECT ? session_start("--join", addr, 2) : MENU_EXTRA_STAY;
	}
	case NET_ROW_CODE:
		if (key != MENU_KEY_SELECT) return MENU_EXTRA_STAY;
		g_code_entry = true;
		g_code_at = 0;
		return MENU_EXTRA_DRAW;
	case NET_ROW_DELAY:
	{
		uint32_t n = g_joy->set_asked;
		g_joy->set_ask[n % CFJ_SET_ASKS].row = CFJ_SET_NET_DELAY;
		g_joy->set_ask[n % CFJ_SET_ASKS].step = key == MENU_KEY_LEFT ? -1 : 1;
		__atomic_store_n(&g_joy->set_asked, n + 1, __ATOMIC_RELEASE);
		return MENU_EXTRA_STAY;
	}
	case NET_ROW_LEAVE: return key == MENU_KEY_SELECT ? session_start(nullptr, nullptr, 0) : MENU_EXTRA_STAY;
	}
	return MENU_EXTRA_STAY;
}

int net_poll()
{
	if (!g_joy || g_code_entry) return MENU_EXTRA_STAY;
	uint32_t s = __atomic_load_n(&g_joy->net_serial, __ATOMIC_ACQUIRE);
	uint32_t d = __atomic_load_n(&g_joy->set_serial, __ATOMIC_ACQUIRE);
	return s != g_net_drawn || d != g_net_set_drawn ? MENU_EXTRA_DRAW : MENU_EXTRA_STAY;
}

// while a session connects, now and then: what it does, and how to stop it
void net_info()
{
	static uint64_t next;
	if (!g_joy || g_joy->net_state != CFJ_NET_CONNECTING || g_net_kind == 0 || menu_present() != 0 || now_ms() < next) return;
	next = now_ms() + 2000;
	char text[160];
	if (g_net_kind == 1)
		snprintf(text, sizeof(text), "\n Hosting a game: waiting\n for the other player\n\n Code %.24s\n\n To stop: OSD, Netplay, Leave",
			g_joy->net_code[0] ? (const char *)g_joy->net_code : "(looking it up)");
	else
		snprintf(text, sizeof(text), "\n Joining a game...\n\n To stop: OSD, Netplay, Leave");
	InfoMessage(text, 2500, "CFJ");
}

pid_t game_start()
{
	if (g_joy)
	{
		g_joy->menu_state = 0;
		g_joy->pause_asked = 0;   // (a new start isn't held)
	}
	menu_extra[0].label = " Pause";
	g_code_entry = false;
	// a session's arguments, for this start only
	const char *net[2] = { g_net_arg[0], g_net_arg[1] };
	g_net_arg[0] = g_net_arg[1] = nullptr;
	if (!net[0]) g_net_kind = 0;
	int log = -1;
	bool quiet = logs_off();
	if (!quiet)
	{
		mkdir(kLogDir, 0755);
		rename(kRunLog, kPrevLog);
		log = open(kRunLog, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
	}
	pid_t pid = fork();
	if (pid == 0)
	{
		prctl(PR_SET_PDEATHSIG, SIGTERM);
		cpu_set_t all;
		CPU_ZERO(&all);
		CPU_SET(0, &all);
		CPU_SET(1, &all);
		sched_setaffinity(0, sizeof(all), &all);
		signal(SIGINT, SIG_DFL);
		signal(SIGTERM, SIG_DFL);
		signal(SIGHUP, SIG_DFL);

		int null = open("/dev/null", O_RDWR);
		if (null >= 0) dup2(null, 0);
		if (log < 0) log = null;
		if (log >= 0)
		{
			dup2(log, 1);
			dup2(log, 2);
		}
		if (chdir(kHome)) _exit(126);
		setenv("CFJ_JOY_SHM", CFJ_JOY_SHM_PATH, 1);
		if (quiet) setenv("CFJ_LOG", "off", 1);   // the game's own log too
		else unsetenv("CFJ_LOG");
		// a test program, named on kTestRun's first line, can stand in for the game until the next boot
		char alt[256] = {};
		FILE *f = fopen(kTestRun, "r");
		if (f)
		{
			if (fgets(alt, sizeof(alt), f)) alt[strcspn(alt, "\r\n")] = 0;
			fclose(f);
		}
		const char *exe = alt[0] ? alt : kGame;
		const char *argv[5] = { exe };
		int argc = 1;
		if (g_mode) argv[argc++] = g_mode;
		for (int i = 0; i < 2 && net[i]; i++) argv[argc++] = net[i];
		execv(exe, (char *const *)argv);
		_exit(127);
	}
	if (log >= 0) close(log);
	return pid;
}

// Each pass waits in input_poll for the pads' next event, so a press is in the game's shared memory at once (with the
// fixed 8 ms sleep before, 4 ms later on average and up to 8). With no event, it waits until just after the next frame
// by Main's frame timer (its autofire's clock, which counts at most a frame a pass), or 8 ms with the OSD up (its keys'
// repeat), so the OSD, the timers and the game's notes are seen as often as before. Passes are at least a millisecond
// apart, so that a descriptor that never stops being ready can't make the loop spin.
const useconds_t kPollUs = 8000;

void pace(struct timespec *last)
{
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	long us = (t.tv_sec - last->tv_sec) * 1000000L + (t.tv_nsec - last->tv_nsec) / 1000;
	if (us >= 0 && us < 1000) usleep(1000 - us);
	clock_gettime(CLOCK_MONOTONIC, last);
}

// runs the OSD and the pads until the game exits; returns its wait status
int game_wait(pid_t pid)
{
	int status = 0;
	uint32_t note_shown = 0;
	struct timespec last = {};
	for (;;)
	{
		pace(&last);
		pid_t rc = waitpid(pid, &status, WNOHANG);
		if (rc == pid) return status;
		if (rc < 0 && errno != EINTR) return -1;

		if (is_fpga_ready(1))
		{
			video_poll();
			frame_timer();
			input_set_wait(user_io_osd_is_visible() ? 8 : frame_timer_wait_ms());
			input_poll(0);
			if (g_joy)
			{
				uint32_t mask[CFJ_JOY_PLAYERS];
				input_get_joy_mask(mask, CFJ_JOY_PLAYERS);
				for (int i = 0; i < CFJ_JOY_PLAYERS; i++) g_joy->joy_mask[i] = mask[i];
				g_joy->pad_turns++;
			}
		}
		else usleep(kPollUs);
		net_info();
		if (g_said && menu_present() == 0)
		{
			InfoMessage(g_said, 2500, "CFJ");
			g_said = nullptr;
		}
		if (g_joy && g_joy->note_serial != note_shown)
		{
			char text[128];
			note_shown = g_joy->note_serial;
			snprintf(text, sizeof(text), "\n\n %.90s", (const char *)g_joy->note);
			InfoMessage(text, 2500, "CFJ");
		}
		HandleUI();
		OsdUpdate();
	}
}

}  // namespace

// Called on game exit and before Main replaces this process on a core change.
void cfj_release_console()
{
	if (g_vt_fd < 0) return;
	if (ioctl(g_vt_fd, KDSETMODE, KD_TEXT))
		logf("KD_TEXT failed: %s", strerror(errno));
	close(g_vt_fd);
	g_vt_fd = -1;
}

int main(int argc, char *argv[])
{
	cpu_set_t set;
	CPU_ZERO(&set);
	CPU_SET(1, &set);
	sched_setaffinity(0, sizeof(set), &set);

	offload_start();
	fpga_io_init();

	if (!logs_off())
	{
		mkdir(kLogDir, 0755);
		g_log = fopen(kLog, "we");
	}
	logf("MiSTer_CFJ %s, core %s, %s", version + 5, argc > 1 ? argv[1] : "?", argc > 2 ? argv[2] : "no mgl");

	if (!is_fpga_ready(1))
	{
		logf("FPGA not ready");
		return 1;
	}

	FindStorage();
	user_io_init(argc > 1 ? argv[1] : "", argc > 2 ? argv[2] : nullptr);
	if (strcasecmp(user_io_get_core_name(), kCoreName))
	{
		logf("core is %s, not %s", user_io_get_core_name(), kCoreName);
		back_to_menu();
	}
	if (cfg.spd_quirk) logf("spd_quirk=%d", cfg.spd_quirk);
	for (int i = 0; i < mgl_get()->count; i++)
	{
		const char *p = mgl_get()->item[i].path;
		if (!strcasecmp(p, "arcade")) g_mode = "--arcade";
		else if (!strcasecmp(p, "us")) g_mode = "--us";
		else if (!strcasecmp(p, "jp")) g_mode = "--jp";
		else if (!strcasecmp(p, "eu")) g_mode = "--eu";
	}
	mgl_get()->done = 1;

	struct sigaction sa = {};
	sa.sa_handler = on_signal;
	sigaction(SIGINT, &sa, nullptr);
	sigaction(SIGTERM, &sa, nullptr);
	sigaction(SIGHUP, &sa, nullptr);

	if (!FileExists(kTestRun, 0) && !FileExists(kGame, 0)) fail(" Missing games/cfj/cfj-pinedra:\n run cfj_setup again");

	joy_open();
	set_ovr_buttons(g_buttons, 0);
	set_ovr_buttons(g_defaults, 1);
	set_ovr_buttons(g_defaults, 2);
	parse_buttons();  // the names in the autofire message too
	input_set_map_name(kMapName);
	pinedra_settings();
	menu_core_entry = 1;  // the OSD's way out: Pinedra's core has no Exit
	menu_extra[0].label = " Pause";
	menu_extra[0].act = pause_act;
	menu_extra[1].label = " Game menu";
	menu_extra[1].act = menu_act;
	menu_extra[2].label = " Game settings";
	menu_extra[2].title = "Game settings";
	menu_extra[2].rows = settings_rows;
	menu_extra[2].act = settings_act;
	menu_extra[2].poll = settings_poll;
	menu_extra[3].label = " Netplay";
	menu_extra[3].title = "Netplay";
	menu_extra[3].rows = net_rows;
	menu_extra[3].act = net_act;
	menu_extra[3].poll = net_poll;
	menu_extra[4].label = " Restart the game";
	menu_extra[4].act = restart_act;
	menu_extra[4].gap = 1;
	acquire_console();
	input_set_joy_passthrough(1);

	// the OSD and pad loop stays on CPU 1, set above: the game's thread runs on CPU 0, where the loop would wait for
	// the game to wait

	for (;;)
	{
		pid_t pid = game_start();
		if (pid < 0) fail(" Cannot start the game");
		g_child_pid = pid;
		logf("game pid %d", pid);

		int status = game_wait(pid);
		g_child_pid = -1;

		if (WIFEXITED(status)) logf("game exit %d", WEXITSTATUS(status));
		else if (WIFSIGNALED(status)) logf("game signal %d", WTERMSIG(status));

		if (g_signal)
		{
			logf("wrapper signal %d", (int)g_signal);
			back_to_menu();
		}
		if (WIFEXITED(status) && WEXITSTATUS(status) == 127) fail(" Cannot start the game");
		// main_mister.c's exits: the data missing or unreadable (logs/last-run.log has the whole of it)
		if (WIFEXITED(status) && WEXITSTATUS(status) == 11)
			fail(" No US disc found. Put\n it in games/cfj/us\n (MISTER.md)", 10);
		if (WIFEXITED(status) && WEXITSTATUS(status) == 12)
			fail(" No arcade DVD found. Put\n jam1-dvd0.chd and\n fghtjam.zip in\n games/cfj/arcade", 10);
		if (WIFEXITED(status) && WEXITSTATUS(status) == 13)
			fail(" No Japanese disc found.\n Put it in games/cfj/jp\n (MISTER.md)", 10);
		if (WIFEXITED(status) && WEXITSTATUS(status) == 14)
			fail(" No European disc found.\n Put it in games/cfj/eu\n (MISTER.md)", 10);
		if (WIFEXITED(status) && WEXITSTATUS(status) == CFJ_RESTART_EXIT)
		{
			logf("the game asked to start again");
			continue;
		}
		back_to_menu();
	}
}
