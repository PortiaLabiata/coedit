#pragma once
#include <inttypes.h>
#include <soem/soem.h>

enum IO_ERR {
	IO_ERR_OK = 0,
	IO_ERR_IFACE,
	IO_ERR_CFG,
	IO_ERR_MAP,
	IO_ERR_THD,
	IO_ERR_STATE,
	IO_ERR_OD,
	IO_ERR_NREADY,
	IO_ERR_GEN,

	IO_ERR_MAX
};

struct io_stats_s {
	int down_cnt;
};

struct od_entry_s {
	ec_OElistt oe;
	size_t idx;
	struct od_entry_s *next;
	struct od_entry_s *prev;
	int32_t values[];
};

int io_init(const char *iface, int slave);
void io_deinit();
int io_bringup();
int io_readod();

int io_write(int index, int subindex, int32_t value);
int io_txpdo(int pdo, int32_t value);

/* Utility */

const char *io_strerr(int err);
void io_getstats(struct io_stats_s *stats);
struct od_entry_s *io_odlist();
const ec_ODlistt *io_getod();
int io_slavebyaddr(int addr);
const ec_slavet *io_slavebyidx(int idx);
int io_findiface(char *dst);
