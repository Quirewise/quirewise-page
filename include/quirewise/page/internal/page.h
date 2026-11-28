#ifndef QUIREWISE_PAGE_INTERNAL_PAGE_H
#define QUIREWISE_PAGE_INTERNAL_PAGE_H

/*
 * Page-building helpers shared by Quirewise::Page and Quirewise::Pdg.
 *
 * This is an internal-but-installed header: it is not part of the stable
 * document API, but the PDG provider is a separate package and needs these
 * page-construction primitives. It contains no PDG/PDZ code.
 */

#include "quirewise/core/core.h"

/* Appends one Fixed page carrying an image block. */
int qw_page_add_image_page(QwDocumentBuilder *builder, const uint8_t *data,
                           size_t size, uint32_t width, uint32_t height,
                           const char *media_type, const char *name);

/* Copies pages [first, last] of a parsed document into `builder`. */
int qw_page_copy_fixed_range(QwDocumentBuilder *builder,
                             const QwDocument *parsed, size_t first, size_t last,
                             size_t *out_copied);

/* Reads a nested PDF (always with R3) into an owned document. */
int qw_page_nested_pdf_read(const uint8_t *pdf, size_t pdf_size,
                            const char *path, QwDocument **out_document,
                            QwReport *report);

/* Guesses an image media type from the first bytes. */
const char *qw_page_media_from_bytes(const uint8_t *data, size_t size);

/* Maps a page-reader status to a QwStatus and records a report error. */
int qw_page_status_to_core(int reader_status, QwReport *report,
                           const char *code);

#endif /* QUIREWISE_PAGE_INTERNAL_PAGE_H */
