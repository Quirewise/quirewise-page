#ifndef QUIREWISE_PAGE_PAGE_DOCUMENT_INTERNAL_H
#define QUIREWISE_PAGE_PAGE_DOCUMENT_INTERNAL_H

#include "quirewise/types/page.h"

int qwpage_document_from_document(const QwPageDocument *source,
                                      QwPageDocument *out_page_document);
int qwpage_document_validate(const QwPageDocument *document);
void qwpage_document_dispose(QwPageDocument *document);
int qwpage_document_acquire(const QwPageDocument *document,
                             size_t index,
                             QwPageImage *out_page);
void qwpage_document_release(const QwPageDocument *document,
                              QwPageImage *page);

#endif
