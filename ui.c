#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include <getopt.h>
#include <curses.h>

#include "io.h"
#include "ui.h"
#include "print.h"
#include "strbuf.h"

#define BUFSIZE 1024
const char *PROMPT = "> ";
const size_t PROMPT_L = 2;

static WINDOW *tab_w, *cmd_w, *err_w, *inf_w = NULL;
static const ec_ODlistt *od = NULL;
static struct od_entry_s *oe_head, *oe_top = NULL;
static struct strbuf_s *strbuf = NULL;

const char *USAGE = "CoEdit - view and edit ECAT CoE OD\n"
					"Usage: coedit -i iface -a addr -d idx\n"
					"-i iface\t- use iface for comms. If not provided, will select first iface with enp or veth prefix;\n"
					"-a addr\t- use slave with configaddr=addr, can be dec, or hex (for hex has to start with 0x;\n"
					"-d idx\t- use slave with internal SOEM index=idx.\n"; 

#define COL_W_SPACER 1

#define COL_W_IDX 6

#define COL_W_SUBIDX 6
#define COL_W_NAME 16
#define COL_W_TYPE 16
#define COL_W_ACCESS 16

#define mvhome() wmove(cmd_w, 0, strbuf->size + PROMPT_L);

void ui_init(ec_ODlistt *_od) {
	initscr();
	noecho();
	cbreak();
	nonl();
	keypad(cmd_w, TRUE);

	inf_w = newwin(1, COLS, 0, 0);
	tab_w = newwin(LINES-3, COLS, 1, 0);
	err_w = newwin(1, COLS, LINES-2, 0);
	cmd_w = newwin(1, COLS, LINES-1, 0);
	nodelay(cmd_w, TRUE);

	// Tight coupling, but idc for now
	od = _od;
	oe_top = oe_head = io_odlist();
	strbuf = strbuf_creat();

	mvwaddstr(cmd_w, 0, 0, PROMPT);
	wrefresh(tab_w);
	wrefresh(cmd_w);
	mvhome();
}

void ui_deinit() {
	delwin(tab_w);
	delwin(cmd_w);
	delwin(err_w);
	delwin(inf_w);
	endwin();
}

static void _draw_column(size_t *pos, size_t width, const char *fmt, ...) {
	static char buf[BUFSIZE] = {0};

	va_list ap;
	va_start(ap, fmt);

	snprintf(buf, BUFSIZE, fmt, ap);
	mvwaddnstr(cmd_w, getcury(cmd_w), *pos, buf, width);
	*pos += width + COL_W_SPACER;

	va_end(ap);
}

static int _ui_draw_entry(struct od_entry_s *entry) {
	const ec_OElistt *oe = &entry->oe;

	for (int i = 0; i < oe->Entries; i++) {
		size_t pos = COL_W_SPACER;
		_draw_column(&pos, COL_W_SUBIDX, "0x%x", i);
		_draw_column(&pos, COL_W_TYPE, dtype2string(oe->DataType[i], oe->BitLength[i]));
		_draw_column(&pos, COL_W_NAME, "%s", oe->Name[i]);
		_draw_column(&pos, COL_W_ACCESS, access2string(oe->ObjAccess[i]));
	}
	return oe->Entries;
}

void ui_draw_od() {
	struct od_entry_s *ptr = oe_top;
	int line = 0;
	for (int i = 0; i < od->Entries; i++) {
		size_t pos = 0;
		_draw_column(&pos, COL_W_IDX, "0x%x", od->Index[i]);
		_draw_column(&pos, COL_W_TYPE, "%s", otype2string(od->DataType[i]));
		_draw_column(&pos, COL_W_NAME, "%s", od->Name[i]);

		line += _ui_draw_entry(ptr) + 1;
		if (line > getmaxy(tab_w)) return;

		ptr = ptr->next;
	}
}

void ui_setinfo(const char *iface, int addr, const char *name) {
	static char _buffer[64] = {0};
	snprintf(_buffer, 64, "%s\t0x%x\t%s", iface, addr, name);
	werase(inf_w);
	mvwaddnstr(inf_w, 0, 0, _buffer, 64);
	wrefresh(inf_w);
	mvhome();
}

static int strbuf_getline_r(struct strbuf_s **saveptr, int c) {
	struct strbuf_s *buf = *saveptr;
	switch (c) {
		case '\r':
			strbuf_end(buf);
			strbuf_begin(buf); // No need for size no more
			return -1;
		case '\b':
			(void)strbuf_pop(buf);
			return c;
		default:
			break;
	}
	if (isalnum(c) || isspace(c)) {
		*saveptr = strbuf_push(buf, c);	
	}
	return c;
}

void ui_erraddn(const char *fmt, ...) {
	static char _buffer[32];
	va_list ap;
	va_start(ap, fmt);

	snprintf(_buffer, 32, fmt, ap);
	mvwaddnstr(err_w, 0, 0, _buffer, 32);
	wrefresh(err_w);

	va_end(ap);
	mvhome();
}

char *ui_getcmd() {
	int c = wgetch(cmd_w);
	switch (c) {
		case ERR:
			break;
		case KEY_NPAGE:
			oe_top = oe_top->next;
			ui_draw_od();
			break;
		case KEY_PPAGE:
			oe_top = oe_top->prev;
			ui_draw_od();
			break;
		case '\b':
			wclrtoeol(cmd_w);
			[[fallthrough]];
		default:
			if (strbuf_getline_r(&strbuf, c) > 0) break;
			wmove(cmd_w, 0, PROMPT_L);
			wclrtoeol(cmd_w);
			return strbuf->str;
	}
	if (isalnum(c)) waddch(cmd_w, c);
	return NULL;
}

#define startswith(a, b) (strncmp(a, b, strlen(b)))
int ui_getarg(int argc, char **argv, struct arg_s *args) {
	int c = 0;
	args->slave_idx = -1;
	args->iface = NULL;

	while ((c = getopt(argc, argv, "i:a:d:h")) > 0) {
		switch (c) {
			case 'i':
				args->iface = optarg;
				break;
			case 'a': {
				int base = startswith(optarg, "0x") ? 16 : 10;
				args->slave_idx = io_slavebyaddr(strtol(optarg, NULL, base));
			}
				break;
			case 'd': {
				int base = startswith(optarg, "0x") ? 16 : 10;
				args->slave_idx = strtol(optarg, NULL, base);
			}
				break;
			case 'h':
				printf("%s", USAGE);
				exit(0);
				break;
			case '?':
				return -1;
		}
	}
	return 0;
}

void ui_setod(ec_ODlistt *_od) {
	od = _od;
}
