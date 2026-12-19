#ifndef QUIREWISE_PAGE_DOCUMENT_H
#define QUIREWISE_PAGE_DOCUMENT_H

/*
 * Quirewise::Page - public document-building helpers.
 *
 * These helpers are part of the installed Page package and are shared by
 * Page itself and by provider packages that project their own container
 * formats onto the Core document model (currently Quirewise::Pdg). They are a
 * stable C11 contract; callers include only public headers and link
 * Quirewise::Page.
 */

#include "quirewise/core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Appends one Fixed page carrying an image block. The bytes and strings are
 * copied into the builder's arena, so the caller keeps ownership of its
 * inputs. Returns QW_STATUS_OK or a negative QwStatus. */
QW_API int qw_page_add_image_page(QwDocumentBuilder *builder,
                                  const uint8_t *data, size_t size,
                                  uint32_t width, uint32_t height,
                                  const char *media_type, const char *name);

/* Copies pages [first, last] of a parsed document into `builder`. On success
 * *out_copied (when non-NULL) receives the number of pages copied. */
QW_API int qw_page_copy_fixed_range(QwDocumentBuilder *builder,
                                    const QwDocument *parsed, size_t first,
                                    size_t last, size_t *out_copied);

/* Reads a nested PDF (always with R3) into an owned document. */
QW_API int qw_page_nested_pdf_read(const uint8_t *pdf, size_t pdf_size,
                                   const char *path,
                                   QwDocument **out_document,
                                   QwReport *report);

/* Guesses an image media type from the first bytes. Returns a static string. */
QW_API const char *qw_page_media_from_bytes(const uint8_t *data, size_t size);

/* Maps a page-reader status to a QwStatus and records a report error. */
QW_API int qw_page_status_to_core(int reader_status, QwReport *report,
                                  const char *code);

#ifdef __cplusplus
}
#endif

#endif /* QUIREWISE_PAGE_DOCUMENT_H */
