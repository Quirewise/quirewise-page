/*
 * The only translation unit that includes the restored v0.3 page headers and
 * the public image pixel API.
 */

#include <stdlib.h>
#include <string.h>

#include "quirewise/page/internal/caj.h"
#include "quirewise/page/internal/ceb.h"
#include "quirewise/page/djvu.h"
#include "quirewise/image/pixels.h"
#include "quirewise/page/internal/uvz_parser.h"

#include "page_reader.h"

typedef struct QwPageReaderDocument {
    const uint8_t *data;
    size_t size;
    int is_uvz;
    QwUvzDocument *uvz;
    size_t page_count;
} QwPageReaderDocument;

static int qwpage_reader_norm(int status) {
    switch (status) {
    case 0:
        return QWPAGE_READER_OK;
    case -1:
        return QWPAGE_READER_INVALID_ARGUMENT;
    case -2:
        return QWPAGE_READER_OUT_OF_MEMORY;
    case -3:
        return QWPAGE_READER_FORMAT;
    case -4:
        return QWPAGE_READER_UNSUPPORTED;
    case -5:
        return QWPAGE_READER_DECODE;
    case -8:
        return QWPAGE_READER_FORMAT;
    case -11:
        return QWPAGE_READER_RESOURCE_LIMIT;
    default:
        return QWPAGE_READER_FORMAT;
    }
}

int qwpage_reader_open(const void *data, size_t size, const char *format,
                       void **out_document) {
    QwPageReaderDocument *document;

    if (data == NULL || size == 0u || format == NULL || out_document == NULL) {
        return QWPAGE_READER_INVALID_ARGUMENT;
    }
    document = (QwPageReaderDocument *)calloc(1, sizeof(*document));
    if (document == NULL) {
        return QWPAGE_READER_OUT_OF_MEMORY;
    }
    document->data = (const uint8_t *)data;
    document->size = size;
    if (strcmp(format, "djvu") == 0 || strcmp(format, "djv") == 0) {
        QwDjvuStatus status;
        size_t count = 0u;
        status = qwpage_djvu_get_page_count(data, size, &count);
        if (status != QW_DJVU_OK) {
            free(document);
            return qwpage_reader_norm((int)status);
        }
        document->page_count = count;
    } else if (strcmp(format, "uvz") == 0) {
        QwUvzStatus status;
        QwUvzDocument *uvz = NULL;
        status = qwpage_uvz_document_open(data, size, &uvz);
        if (status != QW_UVZ_OK) {
            free(document);
            return qwpage_reader_norm((int)status);
        }
        document->is_uvz = 1;
        document->uvz = uvz;
        document->page_count = qwpage_uvz_document_page_count(uvz);
    } else {
        free(document);
        return QWPAGE_READER_UNSUPPORTED;
    }
    *out_document = document;
    return QWPAGE_READER_OK;
}

size_t qwpage_reader_count(const void *document) {
    return document != NULL ? ((const QwPageReaderDocument *)document)->page_count
                            : 0u;
}

static int qwpage_reader_djvu_image(const QwPageReaderDocument *document,
                                    size_t index,
                                    QwPageReaderImage *out_image) {
    QwDjvuImage rendered;
    QwImagePixels image;
    QwDjvuStatus render_status;
    int encode_status;

    memset(&rendered, 0, sizeof(rendered));
    render_status = qwpage_djvu_render_page(document->data, document->size, index, 1u,
                                        &rendered);
    if (render_status != QW_DJVU_OK) {
        return qwpage_reader_norm((int)render_status);
    }
    memset(&image, 0, sizeof(image));
    image.pixels = rendered.pixels;
    image.size = rendered.size;
    image.stride = rendered.stride;
    image.width = (uint32_t)rendered.width;
    image.height = (uint32_t)rendered.height;
    image.format = rendered.format == QW_DJVU_PIXEL_GRAY8
                       ? QWIMAGE_PIXEL_GRAY8
                       : QWIMAGE_PIXEL_RGB24;
    encode_status = (int)qwimage_pixels_encode(&image, QWIMAGE_ENCODE_PNG,
                                               &out_image->data,
                                               &out_image->size);
    out_image->width = image.width;
    out_image->height = image.height;
    out_image->name = NULL;
    out_image->kind = 0;
    qwpage_djvu_image_free(&rendered);
    if (encode_status != QW_STATUS_OK) {
        return qwpage_reader_norm(encode_status);
    }
    return QWPAGE_READER_OK;
}

static int qwpage_reader_uvz_image(QwPageReaderDocument *document,
                                   size_t index,
                                   QwPageReaderImage *out_image) {
    QwUvzPageInfo info;
    QwUvzStatus status;

    memset(&info, 0, sizeof(info));
    status = qwpage_uvz_document_page_info(document->uvz, index, &info);
    if (status != QW_UVZ_OK) {
        return qwpage_reader_norm((int)status);
    }
    status = qwpage_uvz_document_read_page(document->uvz, index, &out_image->data,
                                       &out_image->size);
    if (status != QW_UVZ_OK) {
        return qwpage_reader_norm((int)status);
    }
    out_image->kind = 1;
    out_image->width = 0u;
    out_image->height = 0u;
    out_image->name = NULL;
    if (info.name != NULL) {
        out_image->name = (char *)malloc(strlen(info.name) + 1u);
        if (out_image->name == NULL) {
            qwpage_uvz_page_data_free(out_image->data);
            out_image->data = NULL;
            out_image->size = 0u;
            return QWPAGE_READER_OUT_OF_MEMORY;
        }
        strcpy(out_image->name, info.name);
    }
    {
        QwImagePixels decoded;
        memset(&decoded, 0, sizeof(decoded));
        if (qwimage_pixels_decode(out_image->data, out_image->size,
                                  &decoded) == QW_STATUS_OK) {
            out_image->width = decoded.width;
            out_image->height = decoded.height;
            qwimage_pixels_release(&decoded);
        }
    }
    return QWPAGE_READER_OK;
}

int qwpage_reader_image(const void *document, size_t index,
                        QwPageReaderImage *out_image) {
    const QwPageReaderDocument *page = (const QwPageReaderDocument *)document;
    if (page == NULL || out_image == NULL) {
        return QWPAGE_READER_INVALID_ARGUMENT;
    }
    memset(out_image, 0, sizeof(*out_image));
    if (page->is_uvz) {
        return qwpage_reader_uvz_image((QwPageReaderDocument *)page, index,
                                       out_image);
    }
    return qwpage_reader_djvu_image(page, index, out_image);
}

void qwpage_reader_image_free(QwPageReaderImage *image) {
    if (image == NULL) {
        return;
    }
    if (image->kind == 1) {
        qwpage_uvz_page_data_free(image->data);
    } else if (image->kind == 2) {
        free(image->data);
    } else {
        qwimage_pixels_buffer_release(image->data);
    }
    free(image->name);
    memset(image, 0, sizeof(*image));
}

void qwpage_reader_close(void *document) {
    QwPageReaderDocument *page = (QwPageReaderDocument *)document;
    if (page == NULL) {
        return;
    }
    if (page->uvz != NULL) {
        qwpage_uvz_document_close(page->uvz);
    }
    free(page);
}

static int qwpage_reader_copy_pdf(uint8_t *pdf, size_t pdf_size,
                                  uint8_t **out_pdf, size_t *out_size) {
    uint8_t *copy;
    if (pdf == NULL || pdf_size == 0u) {
        return QWPAGE_READER_FORMAT;
    }
    copy = (uint8_t *)malloc(pdf_size);
    if (copy == NULL) {
        return QWPAGE_READER_OUT_OF_MEMORY;
    }
    memcpy(copy, pdf, pdf_size);
    *out_pdf = copy;
    *out_size = pdf_size;
    return QWPAGE_READER_OK;
}

int qwpage_reader_pdf(const void *data, size_t size, const char *format,
                      uint8_t **out_pdf, size_t *out_size) {
    int status;

    if (data == NULL || size == 0u || format == NULL || out_pdf == NULL ||
        out_size == NULL) {
        return QWPAGE_READER_INVALID_ARGUMENT;
    }
    *out_pdf = NULL;
    *out_size = 0u;
    if (strcmp(format, "caj") == 0) {
        uint8_t *pdf = NULL;
        size_t pdf_size = 0u;
        status = (int)qwpage_caj_extract_classic_pdf(data, size, &pdf, &pdf_size);
        if (status != QW_CAJ_OK) {
            status = (int)qwpage_caj_decrypt_kdh_pdf(data, size, &pdf, &pdf_size);
        }
        if (status != QW_CAJ_OK) {
            if (pdf != NULL) {
                qwpage_caj_pdf_data_free(pdf);
            }
            return QWPAGE_READER_UNSUPPORTED;
        }
        status = qwpage_reader_copy_pdf(pdf, pdf_size, out_pdf, out_size);
        qwpage_caj_pdf_data_free(pdf);
        return status;
    }
    if (strcmp(format, "ceb") == 0) {
        uint8_t *pdf = NULL;
        size_t pdf_size = 0u;
        status = (int)qwpage_ceb_decrypt_to_pdf(data, size, &pdf, &pdf_size);
        if (status != QW_CEB_OK) {
            if (pdf != NULL) {
                qwpage_ceb_pdf_free(pdf);
            }
            return QWPAGE_READER_UNSUPPORTED;
        }
        status = qwpage_reader_copy_pdf(pdf, pdf_size, out_pdf, out_size);
        qwpage_ceb_pdf_free(pdf);
        return status;
    }
    return QWPAGE_READER_UNSUPPORTED;
}

void qwpage_reader_pdf_free(void *pdf) {
    free(pdf);
}




