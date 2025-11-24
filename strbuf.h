#pragma once
#include <stdlib.h>

struct strbuf_s {
	size_t size;
	size_t cap;
	char str[];
};

struct strbuf_s *strbuf_creat();
void strbuf_begin(struct strbuf_s *buf);
void strbuf_end(struct strbuf_s *buf);
struct strbuf_s *strbuf_push(struct strbuf_s *buf, char c);
char strbuf_pop(struct strbuf_s *buf);
void strbuf_free(struct strbuf_s *buf);
