#ifndef QUIREWISE_PAGE_DJVU_H
#define QUIREWISE_PAGE_DJVU_H

/*
 * Quirewise::Page - public DjVu reader contract.
 *
 * DjVu structure probing, page rendering, hidden-text extraction and release
 * are Page capabilities. Provider packages that carry DjVu payloads (such as
 * Quirewise::Pdg) include this installed header; the former
 * quirewise/page/internal/djvu.h path is no longer part of the package.
 * Pixel buffers returned by qwpage_djvu_render_page() are owned by the caller
 * and released with qwpage_djvu_image_free().
 */

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32) && defined(QUIREWISE_PAGE_DJVU_BUILD_SHARED)
#  if defined(QUIREWISE_PAGE_DJVU_EXPORTS)
#    define QUIREWISE_PAGE_DJVU_API __declspec(dllexport)
#  else
#    define QUIREWISE_PAGE_DJVU_API __declspec(dllimport)
#  endif
#elif defined(__GNUC__) && defined(QUIREWISE_PAGE_DJVU_BUILD_SHARED)
#  define QUIREWISE_PAGE_DJVU_API __attribute__((visibility("default")))
#else
#  define QUIREWISE_PAGE_DJVU_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define QUIREWISE_PAGE_DJVU_ABI_VERSION 2u

typedef enum QwDjvuStatus {
    QW_DJVU_OK = 0,
    QW_DJVU_ERR_INVALID_ARGUMENT = -1,
    QW_DJVU_ERR_UNSUPPORTED = -2,
    QW_DJVU_ERR_FORMAT = -3,
    QW_DJVU_ERR_RESOURCE_LIMIT = -4
} QwDjvuStatus;

/*! Return the ABI version compiled into the installed page package. */
QUIREWISE_PAGE_DJVU_API uint32_t qwpage_djvu_abi_version(void);

/* Returns 1 when the input has a DjVu single-page or multipage signature. */
QUIREWISE_PAGE_DJVU_API int qwpage_djvu_is_supported(const void *data, size_t size);

/* Validates the DjVu container structure and returns the declared page count. */
QUIREWISE_PAGE_DJVU_API QwDjvuStatus qwpage_djvu_get_page_count(
    const void *data, size_t size, size_t *out_page_count);

typedef struct QwDjvuPageInfo {
    size_t width;
    size_t height;
    unsigned dpi;
    unsigned version;
    unsigned rotation; /* 0, 90, 180 or 270 degrees clockwise */
} QwDjvuPageInfo;

/*! Fill page geometry and text-layer availability for a page index. */
QUIREWISE_PAGE_DJVU_API QwDjvuStatus qwpage_djvu_get_page_info(
    const void *data, size_t size, size_t page_index, QwDjvuPageInfo *out_info);

typedef enum QwDjvuPixelFormat {
    QW_DJVU_PIXEL_GRAY8 = 1,
    QW_DJVU_PIXEL_RGB24 = 3
} QwDjvuPixelFormat;

typedef struct QwDjvuImage {
    size_t width;
    size_t height;
    size_t stride;
    QwDjvuPixelFormat format;
    uint8_t *pixels;
    size_t size;
} QwDjvuImage;

/* Renders a page to a top-down gray8 or rgb24 buffer. subsample >= 1. */
QUIREWISE_PAGE_DJVU_API QwDjvuStatus qwpage_djvu_render_page(
    const void *data, size_t size, size_t page_index, unsigned subsample,
    QwDjvuImage *out_image);
/*! Release pixels returned by the renderer; NULL is accepted. */
QUIREWISE_PAGE_DJVU_API void qwpage_djvu_image_free(QwDjvuImage *image);

/* Returns the hidden-text layer as NUL-terminated UTF-8, or "" when absent. */
QUIREWISE_PAGE_DJVU_API QwDjvuStatus qwpage_djvu_extract_text(
    const void *data, size_t size, size_t page_index, char **out_text,
    size_t *out_size);
/*! Release a text layer returned by the reader; NULL is accepted. */
QUIREWISE_PAGE_DJVU_API void qwpage_djvu_text_free(char *text);

/*! Return a static human-readable name for a status code. */
QUIREWISE_PAGE_DJVU_API const char *qwpage_djvu_status_string(int status);

#ifdef __cplusplus
}
#endif

#endif
