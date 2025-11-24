#include <pthread.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include "io.h"

#define MSIZE 1024

static ecx_contextt ctx;
static uint8_t iomap[MSIZE] = {0};
static pthread_t io_thd_handle;

static int _io_thd_start(void);
static void *_io_thd(void *);
static struct io_stats_s _stats = {0};
static int expected_wkc = 0;
static ec_ODlistt od;
static bool ready = false;
static int si = 0;

static struct od_entry_s *ode_push(struct od_entry_s *prev, ec_OElistt *oe, size_t index);
void ode_free(struct od_entry_s *head);

static struct od_entry_s *_oe_head = NULL;

// Fragile, but simple and fast
static const char* const _strerr[] = {
	"OK",
	"Couldn't init iface",
	"Couldn't configure slaves",
	"Couldn't map slaves",
	"Couldn't start thread",
	"Couldn't bring slave up",
	"Not ready",
	"Generic",
};

int io_init(const char *iface, int slave) {
	si = slave;
	if (ecx_init(&ctx, iface) < 0) {
		return -IO_ERR_IFACE;
	}
	if (ecx_config_init(&ctx) < 0) {
		return -IO_ERR_CFG;
	}
	if (ecx_config_map_group(&ctx, &iomap, 0) < 0) {
		return -IO_ERR_MAP;
	}
	ec_groupt *group = &ctx.grouplist[0];
	expected_wkc = (group->outputsWKC * 2) + group->inputsWKC;

	for (int i = 0; i < ctx.slavecount; i++) {
		if (ctx.slavelist[i].CoEdetails > 0) {
			ecx_slavembxcyclic(&ctx, i);
		}
	}

	if (_io_thd_start() < 0) {
		return -IO_ERR_THD;
	}

	return IO_ERR_OK;
}

void io_deinit() {
	// ?
	if (io_thd_handle) pthread_cancel(io_thd_handle);
	ecx_close(&ctx);
	ode_free(_oe_head);
}

int io_bringup() {
	ctx.slavelist[si].state = EC_STATE_OPERATIONAL;
	ecx_writestate(&ctx, si);
	ecx_statecheck(&ctx, si, EC_STATE_OPERATIONAL, EC_TIMEOUTSTATE);
	if (ctx.slavelist[si].state != EC_STATE_OPERATIONAL) {
		return -IO_ERR_STATE;
	}
	return IO_ERR_OK;
}

struct od_entry_s *ode_push(struct od_entry_s *prev, ec_OElistt *oe, size_t index) {
	if (oe == NULL) {
		return NULL;
	}

	struct od_entry_s *next = malloc(sizeof(struct od_entry_s) + sizeof(int32_t)*oe->Entries);
	if (next == NULL) {
		return NULL;
	}

	next->prev = prev;
	next->next = NULL;
	prev->next = next;

	next->idx = index;
	return next;
}

void ode_free(struct od_entry_s *head) {
	while (head != NULL) {
		head = head->next;
		free(head);
	}
}

int io_readod() {
	if (ecx_readODlist(&ctx, si, &od) < 0) {
		return -IO_ERR_OD;
	}

	struct od_entry_s *ptr = NULL;
	ptr = _oe_head = malloc(sizeof(struct od_entry_s));	
	ec_OElistt oe = {0};

	for (int i = 0; i < od.Entries; i++) {
		ecx_readOE(&ctx, i, &od, &oe);
		ptr = ode_push(ptr, &oe, i);	
		for (int j = 0; j < oe.Entries; j++) {
			int psize = sizeof(int32_t);
			ecx_SDOread(&ctx, si, od.Index[i], j, TRUE, &psize, &ptr->values[j], EC_TIMEOUTRXM);	
		}
	}
	ready = true;
	return 0;
}

int _io_thd_start() {
	pthread_attr_t attr;
	if (pthread_attr_init(&attr) < 0) {
		return -1;	
	}

	if (pthread_create(&io_thd_handle, &attr, &_io_thd, NULL) < 0) {
		return -1;	
	}

	return 0;
}

void *_io_thd(void *arg) {
	(void)arg;
	struct timespec rqtp = {0, 1000000};
	int wkc = 0;

	while (!ready) {
		nanosleep(&rqtp, NULL);
	}

	ecx_send_processdata(&ctx);	
	while (1) {
		nanosleep(&rqtp, NULL);	

		wkc = ecx_receive_processdata(&ctx, EC_TIMEOUTRXM);
		if (wkc != expected_wkc) {
			_stats.down_cnt++;
		} else {
			_stats.down_cnt = 0;
		}

		ecx_mbxhandler(&ctx, 0, 1);
		ecx_send_processdata(&ctx);
	}
	return NULL;
}

int io_write(int index, int subindex, int32_t value) {
	if (!ready) return -1;
	return ecx_SDOwrite(&ctx, si, index, subindex, TRUE, sizeof(value), &value, EC_TIMEOUTTXM);
}

int io_txpdo(int pdo, int32_t value) {
	if (!ready) return -1;
	int size = sizeof(value);
	return ecx_TxPDO(&ctx, si, pdo, &size, &value, EC_TIMEOUTTXM);
}

/* Utility */

const char *io_strerr(int err) {
	err = -err;
	if (err >= IO_ERR_OK && err < IO_ERR_MAX) {
		return _strerr[err];
	} else {
		return "";
	}
}

void io_getstats(struct io_stats_s *stats) {
	memcpy(stats, &_stats, sizeof(struct io_stats_s));
}

struct od_entry_s *io_odlist() {
	return _oe_head;
}

const ec_ODlistt *io_getod() {
	return &od;
}

int io_slavebyaddr(int addr) {
	if (!ready) return -IO_ERR_NREADY;

	for (int i = 1; i < ctx.slavecount; i++) {
		if (ctx.slavelist[i].configadr == addr) {
			return i;
		}
	}
	return -IO_ERR_GEN;
}

const ec_slavet *io_slavebyidx(int idx) {
	if (idx < 0 || idx > ctx.slavecount) {
		return NULL;
	}
	return &ctx.slavelist[idx];
}

// TODO: DRY
#define startswith(a, b) (strncmp(a, b, strlen(b)) == 0)
int io_findiface(char *dst) {
	ec_adaptert *head, *adapter = NULL;
	head = adapter = ec_find_adapters();
	while (adapter != NULL) {
		if (startswith(adapter->name, "enp") || startswith(adapter->name, "veth")) {
			strncpy(dst, adapter->name, 128);
			ec_free_adapters(head);
			return 0;
		}
	}
	return -1;
}
