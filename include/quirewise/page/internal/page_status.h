#ifndef QUIREWISE_PAGE_PAGE_STATUS_H
#define QUIREWISE_PAGE_PAGE_STATUS_H

#include <stddef.h>

#if defined(_WIN32) && defined(QUIREWISE_PAGE_PAGE_BUILD_SHARED)
#  if defined(QUIREWISE_PAGE_PAGE_EXPORTS)
#    define QUIREWISE_PAGE_PAGE_API __declspec(dllexport)
#  else
#    define QUIREWISE_PAGE_PAGE_API __declspec(dllimport)
#  endif
#elif defined(__GNUC__) && defined(QUIREWISE_PAGE_PAGE_BUILD_SHARED)
#  define QUIREWISE_PAGE_PAGE_API __attribute__((visibility("default")))
#else
#  define QUIREWISE_PAGE_PAGE_API
#endif

enum {
    QWPAGE_OK = 0,
    QWPAGE_ERR_INVALID_ARGUMENT = -1,
    QWPAGE_ERR_OUT_OF_MEMORY = -2,
    QWPAGE_ERR_IO = -3,
    QWPAGE_ERR_FORMAT = -4,
    QWPAGE_ERR_UNSUPPORTED = -5,
    QWPAGE_ERR_DECODE = -6,
    QWPAGE_ERR_EMPTY = -8,
    QWPAGE_ERR_EXTERNAL_DECODER_REQUIRED = -9,
    QWPAGE_ERR_RESOURCE_LIMIT = -11
};

#endif
