#ifndef QUIREWISE_PAGE_COMIC_READER_H
#define QUIREWISE_PAGE_COMIC_READER_H

#include <stddef.h>
#include <stdint.h>

/* QwComicStatus values used by the internal reader. */
#define QWCOMIC_READER_OK 0
#define QWCOMIC_READER_INVALID_ARGUMENT (-1)
#define QWCOMIC_READER_OUT_OF_MEMORY (-2)
#define QWCOMIC_READER_FORMAT (-3)
#define QWCOMIC_READER_UNSUPPORTED (-4)
#define QWCOMIC_READER_RESOURCE_LIMIT (-5)
#define QWCOMIC_READER_EXTRACT (-6)

typedef struct QwComicReaderInfo {
    char *name;          /* malloc-owned UTF-8-ish archive name */
    size_t name_size;
    uint64_t uncompressed_size;
    int is_empty;
} QwComicReaderInfo;

int qwcomic_reader_open(const void *data, size_t size, const char *format,
                        const char *password, void **out_archive);
size_t qwcomic_reader_page_count(const void *archive);
int qwcomic_reader_page_info(const void *archive, size_t index,
                             QwComicReaderInfo *out_info);
void qwcomic_reader_info_free(QwComicReaderInfo *info);
/* Returns page bytes and, when the image codec can read them, pixel size. */
int qwcomic_reader_read_page(void *archive, size_t index, uint8_t **out_data,
                             size_t *out_size, uint32_t *out_width,
                             uint32_t *out_height);
void qwcomic_reader_page_free(uint8_t *data);
void qwcomic_reader_close(void *archive);

#ifdef __cplusplus
}
#endif

#endif /* QUIREWISE_COMIC_READER_H */



