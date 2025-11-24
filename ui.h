#pragma once
#include <soem/soem.h>
#include <stdlib.h>

struct arg_s {
	char *iface;
	int slave_idx;
};

void ui_init(ec_ODlistt *_od);
void ui_deinit();
char *ui_getcmd();
void ui_draw_od();

void ui_erraddn(const char *fmt, ...);
void ui_setinfo(const char *iface, int addr, const char *name);

int ui_getarg(int argc, char **argv, struct arg_s *args);
void ui_setod(ec_ODlistt *_od);
