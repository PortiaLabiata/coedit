#pragma once
#include <soem/soem.h>
#include <stdlib.h>

struct arg_s {
	char *iface;
	int slave_idx;
};

void ui_init(); 
void ui_deinit();
char *ui_getcmd();
void ui_draw_od(const ec_ODlistt *od);

void ui_erraddn(const char *fmt, ...);
void ui_setinfo(const char *iface, int addr, const char *name);

int ui_getarg(int argc, char **argv, struct arg_s *args);
