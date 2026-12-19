/*
 * Page image capability: public Page facade over the public Image pixel API.
 *
 * Provider packages such as Quirewise::Pdg consume images through this
 * translation unit instead of linking Image directly.  Decoded/encoded
 * buffers are copied onto the C heap so the Page contract stays independent
 * of Image-internal ownership details.
 */

#include "quirewise/page/image.h"

#include "quirewise/image/pixels.h"

#include <stdlib.h>
#include <string.h>

static int qwpage_image_png_signature(const void *data, size_t size)
{
    static const uint8_t signature[8] = {
        0x89u, (uint8_t)'P', (uint8_t)'N', (uint8_t)'G',
        0x0Du, 0x0Au, 0x1Au, 0x0Au
    };
    return data != NULL && size >= sizeof(signature) &&
           memcmp(data, signature, sizeof(signature)) == 0;
}

static int qwpage_image_bmp_signature(const void *data, size_t size)
{
    const uint8_t *bytes = (const uint8_t *)data;
    return bytes != NULL && size >= 2u && bytes[0] == (uint8_t)'B' &&
           bytes[1] == (uint8_t)'M';
}

static int qwpage_image_tiff_signature(const void *data, size_t size)
{
    const uint8_t *bytes = (const uint8_t *)data;
    if (bytes == NULL || size < 4u) {
        return 0;
    }
    /* Standard TIFF version 42 and BigTIFF version 43. */
    return (bytes[0] == (uint8_t)'I' && bytes[1] == (uint8_t)'I' &&
            (bytes[2] == 0x2Au || bytes[2] == 0x2Bu) && bytes[3] == 0x00u) ||
           (bytes[0] == (uint8_t)'M' && bytes[1] == (uint8_t)'M' &&
            bytes[2] == 0x00u &&
            (bytes[3] == 0x2Au || bytes[3] == 0x2Bu));
}

static QwStatus qwpage_image_copy_pixels(const QwImagePixels *pixels,
                                         QwPageImage *out_page)
{
    uint8_t *copy;
    int kind;

    if (pixels == NULL || pixels->pixels == NULL || pixels->width == 0u ||
        pixels->height == 0u || pixels->size == 0u) {
        return QW_STATUS_ERR_FORMAT;
    }
    if (pixels->format == QWIMAGE_PIXEL_GRAY8) {
        kind = QW_PAGE_IMAGE_GRAY8;
    } else if (pixels->format == QWIMAGE_PIXEL_RGB24) {
        kind = QW_PAGE_IMAGE_RGB24;
    } else if (pixels->format == QWIMAGE_PIXEL_RGBA32) {
        kind = QW_PAGE_IMAGE_RGBA32;
    } else {
        return QW_STATUS_ERR_UNSUPPORTED;
    }
    copy = (uint8_t *)malloc(pixels->size);
    if (copy == NULL) {
        return QW_STATUS_ERR_OUT_OF_MEMORY;
    }
    memcpy(copy, pixels->pixels, pixels->size);
    out_page->data = copy;
    out_page->size = pixels->size;
    out_page->kind = kind;
    out_page->width = pixels->width;
    out_page->height = pixels->height;
    return QW_STATUS_OK;
}

static QwStatus qwpage_image_decode_common(const void *data, size_t size,
                                           QwPageImage *out_page)
{
    QwImagePixels pixels;
    QwStatus status;

    if (out_page == NULL) {
        return QW_STATUS_ERR_INVALID_ARGUMENT;
    }
    memset(out_page, 0, sizeof(*out_page));
    if (data == NULL || size == 0u) {
        return QW_STATUS_ERR_INVALID_ARGUMENT;
    }
    memset(&pixels, 0, sizeof(pixels));
    status = qwimage_pixels_decode(data, size, &pixels);
    if (status != QW_STATUS_OK) {
        return status;
    }
    status = qwpage_image_copy_pixels(&pixels, out_page);
    qwimage_pixels_release(&pixels);
    return status;
}

int qwpage_image_probe_png(const void *data, size_t size)
{
    return qwpage_image_png_signature(data, size);
}

QwStatus qwpage_image_decode(const void *data, size_t size,
                             QwPageImage *out_page)
{
    return qwpage_image_decode_common(data, size, out_page);
}

QwStatus qwpage_image_decode_png(const void *data, size_t size,
                                 QwPageImage *out_page)
{
    if (out_page == NULL) {
        return QW_STATUS_ERR_INVALID_ARGUMENT;
    }
    memset(out_page, 0, sizeof(*out_page));
    if (!qwpage_image_png_signature(data, size)) {
        return QW_STATUS_ERR_FORMAT;
    }
    return qwpage_image_decode_common(data, size, out_page);
}

QwStatus qwpage_image_decode_bmp(const void *data, size_t size,
                                 QwPageImage *out_page)
{
    if (out_page == NULL) {
        return QW_STATUS_ERR_INVALID_ARGUMENT;
    }
    memset(out_page, 0, sizeof(*out_page));
    if (!qwpage_image_bmp_signature(data, size)) {
        return QW_STATUS_ERR_FORMAT;
    }
    return qwpage_image_decode_common(data, size, out_page);
}

QwStatus qwpage_image_decode_tiff(const uint8_t *data, size_t size,
                                  size_t page_index, QwPageImage *out_page)
{
    QwImagePixels pixels;
    QwStatus status;

    if (out_page == NULL) {
        return QW_STATUS_ERR_INVALID_ARGUMENT;
    }
    memset(out_page, 0, sizeof(*out_page));
    if (!qwpage_image_tiff_signature(data, size)) {
        return QW_STATUS_ERR_FORMAT;
    }
    memset(&pixels, 0, sizeof(pixels));
    status = qwimage_pixels_decode_frame(data, size, page_index, &pixels);
    if (status != QW_STATUS_OK) {
        return status;
    }
    status = qwpage_image_copy_pixels(&pixels, out_page);
    qwimage_pixels_release(&pixels);
    return status;
}

QwStatus qwpage_image_dimensions(const void *data, size_t size,
                                 uint32_t *out_width, uint32_t *out_height)
{
    QwImagePixels pixels;
    QwStatus status;

    if (out_width == NULL || out_height == NULL) {
        return QW_STATUS_ERR_INVALID_ARGUMENT;
    }
    *out_width = 0u;
    *out_height = 0u;
    if (data == NULL || size == 0u) {
        return QW_STATUS_ERR_INVALID_ARGUMENT;
    }
    memset(&pixels, 0, sizeof(pixels));
    status = qwimage_pixels_decode(data, size, &pixels);
    if (status != QW_STATUS_OK) {
        return status;
    }
    *out_width = pixels.width;
    *out_height = pixels.height;
    qwimage_pixels_release(&pixels);
    return QW_STATUS_OK;
}

QwStatus qwpage_image_encode_png(const QwPageImage *image,
                                 uint8_t **out_data, size_t *out_size)
{
    QwImagePixels pixels;
    QwStatus status;
    uint8_t *encoded = NULL;
    size_t encoded_size = 0u;
    uint8_t *copy;
    size_t channels;
    size_t stride;

    if (out_data != NULL) {
        *out_data = NULL;
    }
    if (out_size != NULL) {
        *out_size = 0u;
    }
    if (image == NULL || image->data == NULL || image->width == 0u ||
        image->height == 0u || out_data == NULL || out_size == NULL) {
        return QW_STATUS_ERR_INVALID_ARGUMENT;
    }
    memset(&pixels, 0, sizeof(pixels));
    if (image->kind == QW_PAGE_IMAGE_GRAY8) {
        channels = 1u;
        pixels.format = QWIMAGE_PIXEL_GRAY8;
    } else if (image->kind == QW_PAGE_IMAGE_RGB24) {
        channels = 3u;
        pixels.format = QWIMAGE_PIXEL_RGB24;
    } else {
        return QW_STATUS_ERR_UNSUPPORTED;
    }
    if ((size_t)image->width > SIZE_MAX / channels) {
        return QW_STATUS_ERR_FORMAT;
    }
    stride = (size_t)image->width * channels;
    if ((size_t)image->height > SIZE_MAX / stride) {
        return QW_STATUS_ERR_FORMAT;
    }
    if (image->size != stride * (size_t)image->height) {
        return QW_STATUS_ERR_FORMAT;
    }
    pixels.pixels = (uint8_t *)(uintptr_t)image->data;
    pixels.size = image->size;
    pixels.stride = stride;
    pixels.width = image->width;
    pixels.height = image->height;
    status = qwimage_pixels_encode(&pixels, QWIMAGE_ENCODE_PNG, &encoded,
                                   &encoded_size);
    if (status != QW_STATUS_OK) {
        return status;
    }
    copy = (uint8_t *)malloc(encoded_size != 0u ? encoded_size : 1u);
    if (copy == NULL) {
        qwimage_pixels_buffer_release(encoded);
        return QW_STATUS_ERR_OUT_OF_MEMORY;
    }
    if (encoded_size != 0u) {
        memcpy(copy, encoded, encoded_size);
    }
    qwimage_pixels_buffer_release(encoded);
    *out_data = copy;
    *out_size = encoded_size;
    return QW_STATUS_OK;
}

void qwpage_image_release(QwPageImage *page)
{
    if (page == NULL) {
        return;
    }
    free((void *)(uintptr_t)page->data);
    memset(page, 0, sizeof(*page));
}

void qwpage_image_buffer_release(void *buffer)
{
    free(buffer);
}
