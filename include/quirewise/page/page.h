#ifndef QUIREWISE_PAGE_PAGE_H
#define QUIREWISE_PAGE_PAGE_H

/*
 * Quirewise::Page - page-container readers for the v0.4 contract.
 *
 * The implementation bridges the restored v0.3 page readers. DjVu pages are
 * rendered and re-encoded as PNG; UVZ pages keep their extracted bytes. Both
 * become Fixed pages with embedded image blocks. Read-only T2/B.
 */

#include "quirewise/core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

QW_API const QwProvider *quirewise_page_provider(void);
QW_API QwStatus quirewise_page_register(QwError *error);

#ifdef __cplusplus
}
#endif

#endif /* QUIREWISE_PAGE_PAGE_H */
