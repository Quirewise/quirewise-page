#ifndef QUIREWISE_PAGE_IMAGE_H
#define QUIREWISE_PAGE_IMAGE_H

/*
 * Quirewise::Page - public image capability for page-oriented providers.
 *
 * Quirewise::Image owns the raster codecs and the public pixel interface
 * (quirewise/image/pixels.h). Provider packages that build Core documents
 * from container formats (currently Quirewise::Pdg) do not link Image
 * directly: they obtain raster decode/encode and BMP/PNG/TIFF page handling
 * through this Page contract. Page implements these entry points on top of
 * the public Image pixel API and owns the returned buffers.
 *
 * Buffer ownership: every buffer returned by the decode or encode functions
 * below is allocated on the C heap and owned by the caller. Release a decoded
 * QwPageImage with qwpage_image_release() and an encoded buffer with
 * qwpage_image_buffer_release(); both accept NULL. The allocations use the
 * standard C heap, so an owner may also detach the pointer and free() it.
 * QwPageImage.data is declared const in the Types header; decode functions
 * return ownership through it.
 *
 * Formats: decoded images are GRAY8, RGB24 or (when the underlying codec
 * produces alpha) RGBA32. Encoding accepts packed GRAY8 and RGB24 rows, i.e.
 * size == width * channels * height. The image API's resource ceilings apply
 * (maximum 32768 x 32768 and 20,000,000 decoded pixels); over-budget inputs
 * return QW_STATUS_ERR_RESOURCE_LIMIT.
 *
 * Status: every QwStatus-returning function returns QW_STATUS_OK (0) on
 * success and a negative status on failure. qwpage_image_probe_png is a
 * boolean predicate (1/0) and is not a status code. On failure outputs are
 * reset to zero.
 */

#include <stddef.h>
#include <stdint.h>

#include "quirewise/types/api.h"
#include "quirewise/types/page.h"
#include "quirewise/types/status.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Boolean probe: 1 when data starts with the 8-byte PNG signature. */
QW_API int qwpage_image_probe_png(const void *data, size_t size);

/* Decode the default/first image of data into an owned QwPageImage. */
QW_API QwStatus qwpage_image_decode(const void *data, size_t size,
                                    QwPageImage *out_page);

/* PNG-only decode; returns QW_STATUS_ERR_FORMAT when data is not PNG. */
QW_API QwStatus qwpage_image_decode_png(const void *data, size_t size,
                                        QwPageImage *out_page);

/* BMP-only decode; returns QW_STATUS_ERR_FORMAT when data is not BMP. */
QW_API QwStatus qwpage_image_decode_bmp(const void *data, size_t size,
                                        QwPageImage *out_page);

/* TIFF page decode (0-based page index). */
QW_API QwStatus qwpage_image_decode_tiff(const uint8_t *data, size_t size,
                                         size_t page_index,
                                         QwPageImage *out_page);

/* Query decoded dimensions without returning the pixels. */
QW_API QwStatus qwpage_image_dimensions(const void *data, size_t size,
                                        uint32_t *out_width,
                                        uint32_t *out_height);

/* Encode packed GRAY8/RGB24 pixels as PNG into a new caller-owned buffer. */
QW_API QwStatus qwpage_image_encode_png(const QwPageImage *image,
                                        uint8_t **out_data, size_t *out_size);

/* Release a decoded image and zero it. NULL is accepted. */
QW_API void qwpage_image_release(QwPageImage *page);

/* Release an encoded buffer returned by qwpage_image_encode_png(). NULL is
 * accepted. */
QW_API void qwpage_image_buffer_release(void *buffer);

#ifdef __cplusplus
}
#endif

#endif /* QUIREWISE_PAGE_IMAGE_H */
