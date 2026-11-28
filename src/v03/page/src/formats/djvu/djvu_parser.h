#ifndef QUIREWISE_PAGE_DJVU_PARSER_H
#define QUIREWISE_PAGE_DJVU_PARSER_H

#include <stddef.h>

int qwpage_djvu_probe(const void *data, size_t size);
int qwpage_djvu_parse_page_count(const void *data,
                             size_t size,
                             size_t *out_page_count);

#endif
