/*
 * The only translation unit that includes the restored v0.3 comic headers
 * and the public image pixel API.
 */

#include <stdlib.h>
#include <string.h>

#include "quirewise/page/internal/comic.h"
#include "quirewise/image/pixels.h"

#include "comic_reader.h"

static int qwcomic_reader_format(const char *format) {
    if (format == NULL) {
        return 0;
    }
    if (strcmp(format, "cbz") == 0 || strcmp(format, "zip") == 0) {
        return QWPAGE_COMIC_ARCHIVE_ZIP;
    }
    if (strcmp(format, "cbt") == 0 || strcmp(format, "tar") == 0) {
        return QWPAGE_COMIC_ARCHIVE_USTAR;
    }
    if (strcmp(format, "cb7") == 0 || strcmp(format, "7z") == 0) {
        return QWPAGE_COMIC_ARCHIVE_SEVEN_ZIP;
    }
    if (strcmp(format, "cbr") == 0 || strcmp(format, "rar") == 0) {
        return QWPAGE_COMIC_ARCHIVE_RAR;
    }
    return 0;
}

int qwcomic_reader_open(const void *data, size_t size, const char *format,
                        const char *password, void **out_archive) {
    QwPageArchive *archive = NULL;
    QwPageStatus status;
    int archive_format;

    if (data == NULL || size == 0u || out_archive == NULL) {
        return QWCOMIC_READER_INVALID_ARGUMENT;
    }
    archive_format = qwcomic_reader_format(format);
    if (archive_format == 0) {
        return QWCOMIC_READER_UNSUPPORTED;
    }
    status = qwpage_comic_archive_open(data, size,
                                  (QwPageArchiveFormat)archive_format,
                                  password, &archive);
    if (status != QWPAGE_COMIC_OK) {
        return (int)status;
    }
    *out_archive = archive;
    return QWCOMIC_READER_OK;
}

size_t qwcomic_reader_page_count(const void *archive) {
    return archive != NULL
               ? qwpage_comic_archive_page_count((const QwPageArchive *)archive)
               : 0u;
}

int qwcomic_reader_page_info(const void *archive, size_t index,
                             QwComicReaderInfo *out_info) {
    QwPagePageInfo info;
    QwPageStatus status;

    if (archive == NULL || out_info == NULL) {
        return QWCOMIC_READER_INVALID_ARGUMENT;
    }
    memset(&info, 0, sizeof(info));
    status = qwpage_comic_archive_page_info((const QwPageArchive *)archive, index,
                                        &info);
    if (status != QWPAGE_COMIC_OK) {
        return (int)status;
    }
    memset(out_info, 0, sizeof(*out_info));
    out_info->name = (char *)malloc(info.name_size + 1u);
    if (out_info->name == NULL) {
        return QWCOMIC_READER_OUT_OF_MEMORY;
    }
    if (info.name_size > 0u && info.name_bytes != NULL) {
        memcpy(out_info->name, info.name_bytes, info.name_size);
    }
    out_info->name[info.name_size] = '\0';
    out_info->name_size = info.name_size;
    out_info->uncompressed_size = info.uncompressed_size;
    out_info->is_empty = info.is_empty;
    return QWCOMIC_READER_OK;
}

void qwcomic_reader_info_free(QwComicReaderInfo *info) {
    if (info == NULL) {
        return;
    }
    free(info->name);
    memset(info, 0, sizeof(*info));
}

int qwcomic_reader_read_page(void *archive, size_t index, uint8_t **out_data,
                             size_t *out_size, uint32_t *out_width,
                             uint32_t *out_height) {
    QwPageStatus status;

    if (archive == NULL || out_data == NULL || out_size == NULL) {
        return QWCOMIC_READER_INVALID_ARGUMENT;
    }
    *out_data = NULL;
    *out_size = 0u;
    if (out_width != NULL) {
        *out_width = 0u;
    }
    if (out_height != NULL) {
        *out_height = 0u;
    }
    status = qwpage_comic_archive_read_page((QwPageArchive *)archive, index,
                                        out_data, out_size);
    if (status != QWPAGE_COMIC_OK) {
        return (int)status;
    }
    if (*out_data != NULL && *out_size > 0u) {
        QwImagePixels image;
        memset(&image, 0, sizeof(image));
        if (qwimage_pixels_decode(*out_data, *out_size, &image) ==
            QW_STATUS_OK) {
            if (out_width != NULL) {
                *out_width = image.width;
            }
            if (out_height != NULL) {
                *out_height = image.height;
            }
            qwimage_pixels_release(&image);
        }
    }
    return QWCOMIC_READER_OK;
}

void qwcomic_reader_page_free(uint8_t *data) {
    qwpage_comic_page_data_free(data);
}

void qwcomic_reader_close(void *archive) {
    qwpage_comic_archive_close((QwPageArchive *)archive);
}
