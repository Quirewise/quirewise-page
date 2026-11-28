#ifndef QUIREWISE_PAGE_PAGE_DOCUMENT_INTERNAL_H
#define QUIREWISE_PAGE_PAGE_DOCUMENT_INTERNAL_H

#include "quirewise/base/page_contract.h"

/* Typed page artifact shared by decoders and writers. */
typedef struct QwPageDocument {
    QwBaseDocumentKind kind;
    unsigned flags;
    const uint8_t *pdf_data;
    size_t pdf_size;
    size_t page_count;
    QwBasePageAcquireFn acquire_page;
    QwBasePageReleaseFn release_page;
    void *context;
    /* Non-NULL only when this typed artifact owns its provider context. */
    QwBaseDocumentDisposeFn dispose_context;
} QwPageDocument;

int qwpage_document_from_document(const QwBaseDocument *source,
                                      QwPageDocument *out_page_document);
int qwpage_document_validate(const QwPageDocument *document);
void qwpage_document_dispose(QwPageDocument *document);
int qwpage_document_acquire(const QwPageDocument *document,
                             size_t index,
                             QwBasePageImage *out_page);
void qwpage_document_release(const QwPageDocument *document,
                              QwBasePageImage *page);

#endif
