#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <errno.h>

#include "io.h"
#include "ui.h"

#define EXIT_ERR 127
#define MAXARGS 8

void finish(int code);
int exec_cmd(char *cmd);

int si = 0;

int main(int argc, char **argv) {
	struct arg_s args = {0};
	if (ui_getarg(argc, argv, &args) < 0) {
		fprintf(stderr, "Wrong arguments!\n");	
		exit(EXIT_ERR);
	}

	if (args.iface == NULL) {
		if (io_findiface(args.iface) < 0) {
			fprintf(stderr, "Couldn't find suiting iface!\n");	
			exit(EXIT_ERR);
		}
	}

	int s = 0;
	if ((s = io_init(args.iface, args.slave_idx)) < 0) {
		const char *errs = io_strerr(s);
		fprintf(stderr, "%s\n", errs);
		exit(EXIT_ERR);
	}
	
	if ((s = io_bringup()) < 0) {
		fprintf(stderr, "Couldn't bring slave up\n");
		exit(EXIT_ERR);
	}

	if ((s = io_readod()) < 0) {
		fprintf(stderr, "Couldn't read OD\n");
		exit(EXIT_ERR);
	}

	ui_init(io_getod());
	const ec_slavet *slave = io_slavebyidx(args.slave_idx);
	ui_setinfo(args.iface, slave->configadr, slave->name); 

	char *str = NULL;
	const struct timespec rqtp = {0, 1000000};
	ui_draw_od();

	while (1) {
		nanosleep(&rqtp, NULL);
		if (!(str = ui_getcmd())) continue;
		if (exec_cmd(str) < 0) {
			//ui_erraddn("Invalid command");
		}
	}
	finish(0);

	return 0;
}

void finish(int code) {
	ui_deinit();
	io_deinit();
	exit(code);
}

#define startswith(__s__, __l__) (strncmp(__s__, __l__, strlen(__l__)) == 0)
#define min(__a__, __b__) (__a__ > __b__ ? __b__ : __a__)
int32_t *parseargs(char **args, int num_args) {
	static int32_t arr[4] = {0};
	int base = 0;
	errno = 0;
	for (int i = 0; i < min(num_args, 4); i++) {
		base = startswith(args[1], "0x") ? 16 : 10;
		arr[i] = strtol(args[i+1], NULL, base);
		if (errno == EINVAL || errno == ERANGE) {
			ui_erraddn("Invalid value: %s", args[i+1]);
			return NULL;
		}
	}
	return arr;
}

#define streq(__s1__, __s2__) (strcmp(__s1__, __s2__) == 0)
int exec_cmd(char *cmd) {
	size_t i = 0;
	char *args[MAXARGS] = {0};

	while(i < MAXARGS && (args[i++] = strsep(&cmd, " ")) != NULL) ;	
	
	const char *s = args[0];
	(void)s;
	if (streq(s, "exit")) {
		finish(0);
	} else if (streq(s, "wsdo")) {
		if (i < 4) {
			ui_erraddn("Need at least 3 arguments");
			return -1;
		}
		int32_t *arr = parseargs(args, 3);
		io_write(arr[0], arr[1], arr[2]);
	} else if (streq(s, "wpdo")) {
		if (i < 3) {
			ui_erraddn("Need at least 2 arguments");
			return -1;
		}
		int32_t *arr = parseargs(args, 2);
		io_txpdo(arr[0], arr[1]);	
	}
	return 0;
}
