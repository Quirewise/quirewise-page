#include <stdio.h>
#include <string.h>

#include "quirewise/core/core.h"
#include "quirewise/page/page.h"

#ifndef QW_PAGE_DJVU_FIXTURE
#  define QW_PAGE_DJVU_FIXTURE "bitonal.djvu"
#endif
#ifndef QW_PAGE_UVZ_FIXTURE
#  define QW_PAGE_UVZ_FIXTURE "sample.uvz"
#endif

static int fail(const char *message) {
    fprintf(stderr, "page_test: %s\n", message);
    return 1;
}

static int read_page_file(const char *path, const char *format,
                          QwDocument **out_document, QwReport *report) {
    QwReadOptions options;
    QwSource source;
    QwError error;
    int status;
    qw_read_options_init(&options);
    options.format_hint = format;
    options.source_path = path;
    status = qw_source_file(path, &source, &error);
    if (status != QW_STATUS_OK) {
        return status;
    }
    status = qw_read(&source, &options, out_document, report);
    qw_source_close(&source);
    return status;
}

int main(void) {
    QwError error;
    QwReport *report = NULL;
    QwDocument *document = NULL;
    const QwFixedView *fixed;
    int status;

    qw_error_clear(&error);
    status = quirewise_page_register(&error);
    if (status != QW_STATUS_OK) {
        return fail("registration failed");
    }
    report = qw_report_create();
    if (report == NULL) {
        return fail("report allocation failed");
    }

    status = read_page_file(QW_PAGE_DJVU_FIXTURE, "djvu", &document, report);
    if (status != QW_STATUS_OK || document == NULL) {
        qw_report_destroy(report);
        return fail("DjVu read failed");
    }
    fixed = qw_document_fixed(document);
    if (fixed == NULL || fixed->page_count != 1u ||
        fixed->pages[0].block_count == 0u ||
        fixed->pages[0].blocks[0].kind != QW_FIXED_IMAGE ||
        fixed->pages[0].blocks[0].image.data == NULL ||
        fixed->pages[0].blocks[0].image.size < 8u ||
        memcmp(fixed->pages[0].blocks[0].image.data + 1, "PNG", 3) != 0) {
        qw_document_free(document);
        qw_report_destroy(report);
        return fail("DjVu page did not become a PNG Fixed page");
    }
    qw_document_free(document);
    document = NULL;

    status = read_page_file(QW_PAGE_UVZ_FIXTURE, "uvz", &document, report);
    if (status != QW_STATUS_OK || document == NULL) {
        qw_report_destroy(report);
        return fail("UVZ read failed");
    }
    fixed = qw_document_fixed(document);
    if (fixed == NULL || fixed->page_count != 2u ||
        fixed->pages[0].block_count == 0u ||
        fixed->pages[0].blocks[0].image.size != 4u ||
        memcmp(fixed->pages[0].blocks[0].image.data, "PDG1", 4u) != 0) {
        qw_document_free(document);
        qw_report_destroy(report);
        return fail("UVZ pages were not preserved");
    }
    qw_document_free(document);
    document = NULL;

    qw_document_free(document);
    qw_report_destroy(report);
    puts("page_test: ok");
    return 0;
}
