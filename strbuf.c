#include "strbuf.h"

#define BUF_MIN_SIZE 32

struct strbuf_s *strbuf_creat() {
	struct strbuf_s *buf = malloc(sizeof(struct strbuf_s) + BUF_MIN_SIZE);
	if (buf != NULL) {
		buf->size = 0;
		buf->cap = BUF_MIN_SIZE;
	}
	return buf;
}

void strbuf_begin(struct strbuf_s *buf) {
	buf->size = 0;
}

void strbuf_end(struct strbuf_s *buf) {
	buf->str[buf->size] = 0;
}

struct strbuf_s *strbuf_push(struct strbuf_s *buf, char c) {
	if (buf->size+2 > buf->cap) {
		buf->cap *= 2;
		buf = realloc(buf, sizeof(struct strbuf_s) + buf->cap);
	}
	buf->str[buf->size++] = c;
	return buf;
}

char strbuf_pop(struct strbuf_s *buf) {
	return buf->str[--buf->size];
}

void strbuf_free(struct strbuf_s *buf) {
	free(buf);
}
