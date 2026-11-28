#ifndef QUIREWISE_PAGE_CAJ_H
#define QUIREWISE_PAGE_CAJ_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum QwCajStatus {
    QW_CAJ_OK = 0,
    QW_CAJ_ERR_INVALID_ARGUMENT = -1,
    QW_CAJ_ERR_OUT_OF_MEMORY = -2,
    QW_CAJ_ERR_FORMAT = -3,
    QW_CAJ_ERR_UNSUPPORTED = -4,
    QW_CAJ_ERR_DECODE = -5
} QwCajStatus;

typedef struct QwCajDocument QwCajDocument;
typedef struct QwCajClassicOutlineList QwCajClassicOutlineList;

typedef enum QwCajFigureKind {
    QW_CAJ_FIGURE_PRIVATE_JBIG = 0,
    QW_CAJ_FIGURE_RASTER = 1,
    QW_CAJ_FIGURE_RASTER_BOTTOM_UP = 2,
    QW_CAJ_FIGURE_JBIG2 = 3,
    QW_CAJ_FIGURE_JPEG2000 = 4
} QwCajFigureKind;

typedef struct QwCajPageInfo {
    size_t figure_count;
    size_t encoded_text_size;
    int old_style_text;
    int has_figure_positions;
    int composite_scan_page;
} QwCajPageInfo;

typedef struct QwCajFigureInfo {
    int32_t kind;
    const uint8_t *data;
    size_t size;
    uint16_t x;
    uint16_t y;
} QwCajFigureInfo;

typedef struct QwCajClassicOutlineInfo {
    /* GBK bytes borrowed from the input until the outline list is freed. */
    const uint8_t *title_bytes;
    size_t title_size;
    size_t page_index;
    size_t depth;
} QwCajClassicOutlineInfo;

/* The input buffer is borrowed and must remain valid until document close. */
QwCajStatus qwpage_caj_document_open(const void *data, size_t size,
                                QwCajDocument **out_document);
/*! Return the number of pages in the document. */
size_t qwpage_caj_document_page_count(const QwCajDocument *document);
/*! Fill per-page metadata: figure count, text size and layout flags. */
QwCajStatus qwpage_caj_document_page_info(const QwCajDocument *document,
                                      size_t page_index,
                                      QwCajPageInfo *out_info);
/*! Return one figure record (kind, borrowed bytes, position) for a page. */
QwCajStatus qwpage_caj_document_figure_info(const QwCajDocument *document,
                                        size_t page_index,
                                        size_t figure_index,
                                        QwCajFigureInfo *out_info);
/* Returns the encoded text record range; it may contain a COMPRESSTEXT block. */
QwCajStatus qwpage_caj_document_page_text(const QwCajDocument *document,
                                     size_t page_index,
                                     const uint8_t **out_data,
                                     size_t *out_size);
/* Outline titles are borrowed from data, which must remain alive until free. */
QwCajStatus qwpage_caj_classic_outlines_parse(
    const void *data, size_t size,
    QwCajClassicOutlineList **out_outlines);
/*! Return the number of parsed classic outline entries. */
size_t qwpage_caj_classic_outline_count(
    const QwCajClassicOutlineList *outlines);
/*! Return one classic outline entry by index. */
QwCajStatus qwpage_caj_classic_outline_get(
    const QwCajClassicOutlineList *outlines, size_t index,
    QwCajClassicOutlineInfo *out_info);
/*! Release an outline list; NULL is accepted. */
void qwpage_caj_classic_outlines_free(QwCajClassicOutlineList *outlines);
/* Outputs are owned and released with qw_caj_pdf_data_free. */
QwCajStatus qwpage_caj_extract_classic_pdf(const void *data, size_t size,
                                       uint8_t **out_pdf,
                                       size_t *out_pdf_size);
/*! Decrypt a KDH-protected PDF and return the plain bytes. */
QwCajStatus qwpage_caj_decrypt_kdh_pdf(const void *data, size_t size,
                                   uint8_t **out_pdf,
                                   size_t *out_pdf_size);
/*! Release PDF bytes returned by the CAJ extract or decrypt functions. */
void qwpage_caj_pdf_data_free(uint8_t *pdf_data);
/*! Close a document opened by qw_caj_document_open(). */
void qwpage_caj_document_close(QwCajDocument *document);

#ifdef __cplusplus
}
#endif

#endif
