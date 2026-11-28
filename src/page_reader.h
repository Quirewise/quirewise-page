#ifndef QUIREWISE_PAGE_READER_H
#define QUIREWISE_PAGE_READER_H

#include <stddef.h>
#include <stdint.h>

#define QWPAGE_READER_OK 0
#define QWPAGE_READER_INVALID_ARGUMENT (-1)
#define QWPAGE_READER_OUT_OF_MEMORY (-2)
#define QWPAGE_READER_FORMAT (-3)
#define QWPAGE_READER_UNSUPPORTED (-4)
#define QWPAGE_READER_DECODE (-5)
#define QWPAGE_READER_RESOURCE_LIMIT (-6)

typedef struct QwPageReaderImage {
    uint8_t *data;      /* malloc-owned page bytes */
    size_t size;
    uint32_t width;
    uint32_t height;
    char *name;         /* optional malloc-owned name */
    int kind;           /* 0 = image-codec buffer, 1 = UVZ page buffer,
                           2 = plain malloc-owned image buffer */
} QwPageReaderImage;

int qwpage_reader_open(const void *data, size_t size, const char *format,
                       void **out_document);
size_t qwpage_reader_count(const void *document);
int qwpage_reader_image(const void *document, size_t index,
                        QwPageReaderImage *out_image);
void qwpage_reader_image_free(QwPageReaderImage *image);
void qwpage_reader_close(void *document);

/* CAJ/CEB -> complete PDF, copied into a malloc-owned buffer. */
int qwpage_reader_pdf(const void *data, size_t size, const char *format,
                      uint8_t **out_pdf, size_t *out_size);
void qwpage_reader_pdf_free(void *pdf);

#ifdef __cplusplus
}
#endif

#endif /* QUIREWISE_PAGE_READER_H */

