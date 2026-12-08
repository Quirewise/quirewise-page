#ifndef QUIREWISE_COMIC_COMIC_H
#define QUIREWISE_COMIC_COMIC_H

/*
 * Quirewise::Comic - comic-container provider for the v0.4 contract.
 *
 * The implementation bridges the restored v0.3 comic reader. CBZ/CBT/CB7/CBR
 * pages become Fixed pages with embedded page bytes. This is a T2/B read-only
 * provider; the restored comic library has no archive writer.
 */

#include "quirewise/core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

QW_API const QwProvider *quirewise_comic_provider(void);
QW_API QwStatus quirewise_comic_register(QwError *error);

#ifdef __cplusplus
}
#endif

#endif /* QUIREWISE_COMIC_COMIC_H */
