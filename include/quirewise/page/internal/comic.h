#ifndef QUIREWISE_PAGE_COMIC_H
#define QUIREWISE_PAGE_COMIC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum QwPageStatus {
    QWPAGE_COMIC_OK = 0,
    QWPAGE_COMIC_ERR_INVALID_ARGUMENT = -1,
    QWPAGE_COMIC_ERR_OUT_OF_MEMORY = -2,
    QWPAGE_COMIC_ERR_FORMAT = -3,
    QWPAGE_COMIC_ERR_UNSUPPORTED = -4,
    QWPAGE_COMIC_ERR_RESOURCE_LIMIT = -5,
    QWPAGE_COMIC_ERR_EXTRACT = -6
} QwPageStatus;

typedef enum QwPageArchiveFormat {
    QWPAGE_COMIC_ARCHIVE_ZIP = 1,
    QWPAGE_COMIC_ARCHIVE_USTAR = 2,
    QWPAGE_COMIC_ARCHIVE_SEVEN_ZIP = 3,
    QWPAGE_COMIC_ARCHIVE_RAR = 4
} QwPageArchiveFormat;

typedef struct QwPageArchive QwPageArchive;

typedef struct QwPagePageInfo {
    /* Filename bytes preserve the archive's encoding and are borrowed until
     * the archive is closed; they are not guaranteed to be UTF-8. */
    const uint8_t *name_bytes;
    size_t name_size;
    uint64_t uncompressed_size;
    int is_empty;
} QwPagePageInfo;

/* The container input is borrowed until archive close. password may be NULL
 * for unencrypted ZIP archives and is ignored for USTAR containers. */
QwPageStatus qwpage_comic_archive_open(const void *data, size_t size,
                                   QwPageArchiveFormat format,
                                   const char *password,
                                   QwPageArchive **out_archive);
/*! Return the archive container format (ZIP, TAR, 7z, ...). */
QwPageArchiveFormat qwpage_comic_archive_format(
    const QwPageArchive *archive);
/*! Return the number of pages in the archive. */
size_t qwpage_comic_archive_page_count(const QwPageArchive *archive);
/*! Fill one page's name, byte size and dimensions. */
QwPageStatus qwpage_comic_archive_page_info(const QwPageArchive *archive,
                                         size_t page_index,
                                         QwPagePageInfo *out_info);
/* Returned page bytes are owned by the caller and released with
 * qwpage_comic_page_data_free. */
QwPageStatus qwpage_comic_archive_read_page(QwPageArchive *archive,
                                         size_t page_index,
                                         uint8_t **out_data,
                                         size_t *out_size);
/*! Release a document returned by the parser; NULL is accepted. */
void qwpage_comic_page_data_free(uint8_t *data);
/*! Close an archive opened by the reader; NULL is accepted. */
void qwpage_comic_archive_close(QwPageArchive *archive);

#ifdef __cplusplus
}
#endif

#endif
