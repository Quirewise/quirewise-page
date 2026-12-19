#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "quirewise/core/core.h"
#include "quirewise/page/page.h"

#include "page_reader.h"
#include "quirewise/page/document.h"

/* --------------------------------------------------------------- formats --- */

static const char *const qw_page_formats[] = {"djvu", "uvz", "ceb", "caj"};

static const QwExtension qw_page_extensions[] = {
    {".djvu", "djvu"}, {".djv", "djvu"}, {".uvz", "uvz"},
    {".ceb", "ceb"},   {".caj", "caj"}};

static const QwMagic qw_page_magic[] = {
    {(const uint8_t *)"CAJ\0", 4u, 0u, "caj", 100}};

/* ---------------------------------------------------------------- helpers --- */

static const char *qw_page_basename(const char *path) {
    const char *slash;
    const char *backslash;
    const char *base;
    if (path == NULL) {
        return "page";
    }
    slash = strrchr(path, '/');
    backslash = strrchr(path, '\\');
    base = path;
    if (slash != NULL && slash + 1 > base) {
        base = slash + 1;
    }
    if (backslash != NULL && backslash + 1 > base) {
        base = backslash + 1;
    }
    return base[0] != '\0' ? base : "page";
}

static int qw_page_ends_with(const char *name, const char *suffix) {
    size_t name_length;
    size_t suffix_length;
    size_t index;
    if (name == NULL || suffix == NULL) {
        return 0;
    }
    name_length = strlen(name);
    suffix_length = strlen(suffix);
    if (name_length < suffix_length) {
        return 0;
    }
    name += name_length - suffix_length;
    for (index = 0; index < suffix_length; index++) {
        if (tolower((unsigned char)name[index]) !=
            tolower((unsigned char)suffix[index])) {
            return 0;
        }
    }
    return 1;
}

static const char *qw_page_media_type(const char *format, const char *name) {
    if (format != NULL && (strcmp(format, "djvu") == 0 ||
                           strcmp(format, "djv") == 0)) {
        return "image/png";
    }
    if (qw_page_ends_with(name, ".png")) {
        return "image/png";
    }
    if (qw_page_ends_with(name, ".jpg") || qw_page_ends_with(name, ".jpeg")) {
        return "image/jpeg";
    }
    if (qw_page_ends_with(name, ".gif")) {
        return "image/gif";
    }
    if (qw_page_ends_with(name, ".webp")) {
        return "image/webp";
    }
    if (qw_page_ends_with(name, ".bmp")) {
        return "image/bmp";
    }
    return "application/octet-stream";
}

int qw_page_status_to_core(int reader_status, QwReport *report,
                                  const char *code) {
    QwStatus status;
    switch (reader_status) {
    case QWPAGE_READER_INVALID_ARGUMENT:
        status = QW_STATUS_ERR_INVALID_ARGUMENT;
        break;
    case QWPAGE_READER_OUT_OF_MEMORY:
        status = QW_STATUS_ERR_OUT_OF_MEMORY;
        break;
    case QWPAGE_READER_FORMAT:
        status = QW_STATUS_ERR_FORMAT;
        break;
    case QWPAGE_READER_UNSUPPORTED:
        status = QW_STATUS_ERR_UNSUPPORTED;
        break;
    case QWPAGE_READER_DECODE:
        status = QW_STATUS_ERR_DECODE;
        break;
    case QWPAGE_READER_RESOURCE_LIMIT:
        status = QW_STATUS_ERR_RESOURCE_LIMIT;
        break;
    default:
        status = QW_STATUS_ERR_INTERNAL;
        break;
    }
    if (report != NULL) {
        qw_report_add_error(report, status, code,
                            "the page reader rejected the input");
    }
    return status;
}

const char *qw_page_media_from_bytes(const uint8_t *data, size_t size) {
    if (data == NULL || size < 4u) {
        return "application/octet-stream";
    }
    if (size >= 8u && data[0] == 0x89u && data[1] == 'P' && data[2] == 'N' &&
        data[3] == 'G') {
        return "image/png";
    }
    if (data[0] == 0xFFu && data[1] == 0xD8u) {
        return "image/jpeg";
    }
    if (data[0] == 'B' && data[1] == 'M') {
        return "image/bmp";
    }
    if (size >= 12u && data[4] == 'j' && data[5] == 'P' &&
        data[6] == ' ' && data[7] == ' ') {
        return "image/jp2";
    }
    return "application/octet-stream";
}

static int qw_page_copy_image(QwArena *arena, QwImage *dst,
                              const QwImage *src) {
    dst->media_type = src->media_type != NULL
                          ? qw_arena_strdup(arena, src->media_type)
                          : NULL;
    dst->name = src->name != NULL ? qw_arena_strdup(arena, src->name) : NULL;
    dst->href = src->href != NULL ? qw_arena_strdup(arena, src->href) : NULL;
    dst->alt = src->alt != NULL ? qw_arena_strdup(arena, src->alt) : NULL;
    dst->pixel_width = src->pixel_width;
    dst->pixel_height = src->pixel_height;
    dst->size = src->size;
    if (src->data != NULL && src->size > 0u) {
        uint8_t *copy = (uint8_t *)qw_arena_alloc(arena, src->size, 1);
        if (copy == NULL) {
            return QW_STATUS_ERR_OUT_OF_MEMORY;
        }
        memcpy(copy, src->data, src->size);
        dst->data = copy;
    }
    return QW_STATUS_OK;
}

static int qw_page_copy_text_run(QwArena *arena, QwFixedTextRun *dst,
                                 const QwFixedTextRun *src) {
    dst->text = qw_arena_strdup(arena, src->text != NULL ? src->text : "");
    dst->font_name = src->font_name != NULL
                         ? qw_arena_strdup(arena, src->font_name)
                         : NULL;
    dst->bbox = src->bbox;
    dst->font_size = src->font_size;
    dst->color = src->color;
    dst->transform = src->transform;
    dst->has_transform = src->has_transform;
    return dst->text != NULL ? QW_STATUS_OK : QW_STATUS_ERR_OUT_OF_MEMORY;
}

static int qw_page_copy_cell(QwArena *arena, QwCell *dst, const QwCell *src) {
    size_t index;
    dst->row = src->row;
    dst->column = src->column;
    dst->row_span = src->row_span;
    dst->column_span = src->column_span;
    dst->is_header = src->is_header;
    dst->text = src->text != NULL ? qw_arena_strdup(arena, src->text) : NULL;
    dst->bbox = src->bbox;
    dst->has_bbox = src->has_bbox;
    if (src->run_count == 0u) {
        return QW_STATUS_OK;
    }
    dst->runs = (QwRun *)qw_arena_alloc(arena, src->run_count * sizeof(QwRun),
                                        8);
    if (dst->runs == NULL) {
        return QW_STATUS_ERR_OUT_OF_MEMORY;
    }
    dst->run_count = src->run_count;
    for (index = 0; index < src->run_count; index++) {
        QwRun *run = &dst->runs[index];
        const QwRun *source = &src->runs[index];
        run->text = qw_arena_strdup(arena, source->text != NULL
                                               ? source->text
                                               : "");
        if (run->text == NULL) {
            return QW_STATUS_ERR_OUT_OF_MEMORY;
        }
        run->style = source->style;
        run->style.font_family = source->style.font_family != NULL
                                     ? qw_arena_strdup(
                                           arena, source->style.font_family)
                                     : NULL;
        run->style.font_name = source->style.font_name != NULL
                                   ? qw_arena_strdup(arena,
                                                     source->style.font_name)
                                   : NULL;
        run->style.language = source->style.language != NULL
                                  ? qw_arena_strdup(arena,
                                                    source->style.language)
                                  : NULL;
        run->href = source->href != NULL
                        ? qw_arena_strdup(arena, source->href)
                        : NULL;
        run->bbox = source->bbox;
        run->has_bbox = source->has_bbox;
        run->confidence = source->confidence;
        run->has_confidence = source->has_confidence;
    }
    return QW_STATUS_OK;
}

static int qw_page_copy_fixed_table(QwArena *arena, QwFixedBlock *dst,
                                    const QwFixedBlock *src) {
    size_t index;
    if (src->table.cell_count == 0u) {
        return QW_STATUS_OK;
    }
    dst->table = src->table;
    dst->table.cells = (QwCell *)qw_arena_alloc(
        arena, src->table.cell_count * sizeof(QwCell), 8);
    if (dst->table.cells == NULL) {
        return QW_STATUS_ERR_OUT_OF_MEMORY;
    }
    for (index = 0; index < src->table.cell_count; index++) {
        int status = qw_page_copy_cell(arena, &dst->table.cells[index],
                                       &src->table.cells[index]);
        if (status != QW_STATUS_OK) {
            return status;
        }
    }
    return QW_STATUS_OK;
}

static int qw_page_copy_fixed_block(QwArena *arena, QwFixedPage *page,
                                    const QwFixedBlock *src) {
    QwFixedBlock *dst = qw_fixed_page_add_block(page, src->kind);
    size_t index;
    int status;
    if (dst == NULL) {
        return QW_STATUS_ERR_OUT_OF_MEMORY;
    }
    dst->layer = src->layer;
    dst->bbox = src->bbox;
    dst->confidence = src->confidence;
    dst->has_confidence = src->has_confidence;
    if (src->text_run_count > 0u) {
        dst->text_runs = (QwFixedTextRun *)qw_arena_alloc(
            arena, src->text_run_count * sizeof(QwFixedTextRun), 8);
        if (dst->text_runs == NULL) {
            return QW_STATUS_ERR_OUT_OF_MEMORY;
        }
        dst->text_run_count = src->text_run_count;
        for (index = 0; index < src->text_run_count; index++) {
            status = qw_page_copy_text_run(arena, &dst->text_runs[index],
                                           &src->text_runs[index]);
            if (status != QW_STATUS_OK) {
                return status;
            }
        }
    }
    if (src->kind == QW_FIXED_IMAGE) {
        status = qw_page_copy_image(arena, &dst->image, &src->image);
        if (status != QW_STATUS_OK) {
            return status;
        }
    } else if (src->kind == QW_FIXED_TABLE) {
        status = qw_page_copy_fixed_table(arena, dst, src);
        if (status != QW_STATUS_OK) {
            return status;
        }
    } else if (src->kind == QW_FIXED_PATH) {
        dst->path_data = src->path_data != NULL
                             ? qw_arena_strdup(arena, src->path_data)
                             : NULL;
        dst->stroke_color = src->stroke_color;
        dst->fill_color = src->fill_color;
        dst->line_width = src->line_width;
    }
    return QW_STATUS_OK;
}

static int qw_page_copy_fixed_page(QwDocumentBuilder *builder,
                                   const QwFixedPage *source) {
    QwArena *arena = qw_document_builder_arena(builder);
    QwFixedPage *page;
    size_t block_index;
    if (source == NULL) {
        return QW_STATUS_ERR_FORMAT;
    }
    page = qw_builder_add_fixed_page(builder, source->width, source->height,
                                     source->rotation);
    if (page == NULL) {
        return QW_STATUS_ERR_OUT_OF_MEMORY;
    }
    for (block_index = 0; block_index < source->block_count; block_index++) {
        int status = qw_page_copy_fixed_block(arena, page,
                                              &source->blocks[block_index]);
        if (status != QW_STATUS_OK) {
            return status;
        }
    }
    if (source->reading_order_count > 0u && source->reading_order != NULL) {
        size_t *order = (size_t *)qw_arena_alloc(
            arena, source->reading_order_count * sizeof(size_t), 8);
        if (order == NULL) {
            return QW_STATUS_ERR_OUT_OF_MEMORY;
        }
        memcpy(order, source->reading_order,
               source->reading_order_count * sizeof(size_t));
        (void)qw_fixed_page_set_reading_order(
            page, order, source->reading_order_count,
            source->reading_order_confidence,
            source->has_reading_order_confidence);
    }
    return QW_STATUS_OK;
}

int qw_page_copy_fixed_range(QwDocumentBuilder *builder,
                             const QwDocument *parsed, size_t first,
                             size_t last, size_t *out_copied) {
    const QwFixedView *fixed = qw_document_fixed(parsed);
    size_t page_index;
    size_t copied = 0u;

    if (out_copied != NULL) {
        *out_copied = 0u;
    }
    if (fixed == NULL) {
        return QW_STATUS_ERR_FORMAT;
    }
    if (fixed->page_count == 0u) {
        return QW_STATUS_OK;
    }
    if (first > last) {
        return QW_STATUS_ERR_INVALID_ARGUMENT;
    }
    if (last >= fixed->page_count) {
        last = fixed->page_count - 1u;
    }
    for (page_index = first; page_index <= last; page_index++) {
        int status = qw_page_copy_fixed_page(builder, &fixed->pages[page_index]);
        if (status != QW_STATUS_OK) {
            return status;
        }
        copied++;
    }
    if (out_copied != NULL) {
        *out_copied = copied;
    }
    return QW_STATUS_OK;
}

int qw_page_add_image_page(QwDocumentBuilder *builder, const uint8_t *data,
                           size_t size, uint32_t width, uint32_t height,
                           const char *media_type, const char *name) {
    QwArena *arena;
    QwFixedPage *page;
    QwFixedBlock *block;
    uint8_t *copy;
    size_t zero = 0u;
    double page_width;
    double page_height;

    if (builder == NULL) {
        return QW_STATUS_ERR_INVALID_ARGUMENT;
    }
    arena = qw_document_builder_arena(builder);
    page_width = width > 0u ? (double)width : 612.0;
    page_height = height > 0u ? (double)height : 792.0;
    page = qw_builder_add_fixed_page(builder, page_width, page_height, 0);
    if (page == NULL) {
        return QW_STATUS_ERR_OUT_OF_MEMORY;
    }
    block = qw_fixed_page_add_block(page, QW_FIXED_IMAGE);
    if (block == NULL) {
        return QW_STATUS_ERR_OUT_OF_MEMORY;
    }
    copy = (uint8_t *)qw_arena_alloc(arena, size > 0u ? size : 1u, 1);
    if (copy == NULL) {
        return QW_STATUS_ERR_OUT_OF_MEMORY;
    }
    if (size > 0u) {
        memcpy(copy, data, size);
    }
    block->bbox.x0 = 0.0;
    block->bbox.y0 = 0.0;
    block->bbox.x1 = page_width;
    block->bbox.y1 = page_height;
    block->confidence = 0.95;
    block->has_confidence = 1;
    block->image.data = copy;
    block->image.size = size;
    block->image.pixel_width = width;
    block->image.pixel_height = height;
    block->image.media_type = qw_arena_strdup(
        arena, media_type != NULL ? media_type : "application/octet-stream");
    block->image.name = qw_arena_strdup(arena, name != NULL ? name : "");
    if (block->image.media_type == NULL || block->image.name == NULL) {
        return QW_STATUS_ERR_OUT_OF_MEMORY;
    }
    (void)qw_fixed_page_set_reading_order(page, &zero, 1u, 0.95, 1);
    return QW_STATUS_OK;
}

int qw_page_nested_pdf_read(const uint8_t *pdf, size_t pdf_size,
                            const char *path, QwDocument **out_document,
                            QwReport *report) {
    QwSource nested;
    QwReadOptions options;
    QwReport *nested_report;
    QwDocument *parsed = NULL;
    int status;

    if (out_document == NULL) {
        return QW_STATUS_ERR_INVALID_ARGUMENT;
    }
    *out_document = NULL;
    status = qw_source_memory(pdf, pdf_size, &nested);
    if (status != QW_STATUS_OK) {
        return status;
    }
    qw_read_options_init(&options);
    options.format_hint = "pdf";
    options.source_path = path;
    /* CAJ/CEB frequently carry a syntactically valid PDF whose xref was
     * dropped by the producer; rebuilding it is part of the container decode,
     * not an optional user repair. */
    options.repair_level = QW_REPAIR_R3;
    nested_report = qw_report_create();
    if (nested_report == NULL) {
        qw_source_close(&nested);
        return QW_STATUS_ERR_OUT_OF_MEMORY;
    }
    status = qw_read(&nested, &options, &parsed, nested_report);
    qw_source_close(&nested);
    if (status != QW_STATUS_OK || parsed == NULL) {
        const QwError *error = qw_report_error(nested_report);
        if (report != NULL && error != NULL) {
            qw_report_set_error(report, error);
        }
        qw_report_destroy(nested_report);
        return status != QW_STATUS_OK ? status : QW_STATUS_ERR_FORMAT;
    }
    qw_report_destroy(nested_report);
    *out_document = parsed;
    return QW_STATUS_OK;
}

static int qw_page_read_pdf_buffer(QwDocumentBuilder *builder,
                                   QwReport *report, const uint8_t *pdf,
                                   size_t pdf_size, const char *format,
                                   const char *path, size_t source_size,
                                   const QwReadOptions *options) {
    QwDocument *parsed = NULL;
    QwMetadata *metadata;
    size_t copied = 0u;
    size_t first = 0u;
    size_t last;
    int status;

    status = qw_page_nested_pdf_read(pdf, pdf_size, path, &parsed, report);
    if (status != QW_STATUS_OK) {
        return status;
    }
    status = qw_document_builder_set_source(builder, format, source_size, path);
    if (status == QW_STATUS_OK) {
        status = qw_document_builder_enable_view(builder, QW_VIEW_FIXED);
    }
    last = qw_document_fixed(parsed) != NULL &&
                   qw_document_fixed(parsed)->page_count > 0u
               ? qw_document_fixed(parsed)->page_count - 1u
               : 0u;
    if (options != NULL && options->has_page_range) {
        first = options->page_first;
        last = options->page_last < last ? options->page_last : last;
    }
    if (status == QW_STATUS_OK && first <= last) {
        status = qw_page_copy_fixed_range(builder, parsed, first, last, &copied);
    }
    if (status == QW_STATUS_OK) {
        (void)qw_document_builder_add_warning(
            builder, "page/pdf_projection",
            "the page container was decoded through an intermediate PDF", NULL);
        metadata = qw_document_builder_metadata(builder);
        if (metadata != NULL) {
            metadata->page_count = copied;
            metadata->has_page_count = 1;
        }
        if (report != NULL) {
            QwMetrics *metrics = qw_report_metrics(report);
            metrics->bytes_read = source_size;
            metrics->pages = copied;
        }
    }
    qw_document_free(parsed);
    return status;
}

/* ------------------------------------------------------------------ read --- */

static int qw_page_read(const QwProvider *provider, QwSource *source,
                        const QwReadOptions *options,
                        QwDocumentBuilder *builder, QwReport *report) {
    QwBuffer raw;
    QwLimits limits;
    QwError error;
    QwArena *arena;
    QwMetadata *metadata;
    void *document = NULL;
    size_t page_count;
    size_t first_page;
    size_t last_page;
    size_t page_index;
    const char *format;
    const char *path;
    int status;

    (void)provider;
    format = options != NULL && options->format_hint != NULL
                 ? options->format_hint
                 : "djvu";
    path = options != NULL ? options->source_path : NULL;

    qw_limits_init(&limits);
    if (options != NULL) {
        limits = options->limits;
    }
    qw_limits_apply_defaults(&limits);
    qw_buffer_init(&raw);
    qw_error_clear(&error);
    status = qw_source_read_all(source, &raw, &limits, &error);
    if (status != QW_STATUS_OK) {
        if (report != NULL) {
            qw_report_set_error(report, &error);
        }
        qw_buffer_free(&raw);
        return status;
    }
    if (strcmp(format, "caj") == 0 || strcmp(format, "ceb") == 0) {
        uint8_t *pdf = NULL;
        size_t pdf_size = 0u;
        status = qwpage_reader_pdf(raw.data, raw.size, format, &pdf, &pdf_size);
        if (status != QWPAGE_READER_OK) {
            qw_buffer_free(&raw);
            return qw_page_status_to_core(status, report, "page/pdf_failed");
        }
        status = qw_page_read_pdf_buffer(builder, report, pdf, pdf_size, format,
                                         path, raw.size, options);
        qwpage_reader_pdf_free(pdf);
        qw_buffer_free(&raw);
        return status;
    }

    status = qwpage_reader_open(raw.data, raw.size, format, &document);
    if (status != QWPAGE_READER_OK) {
        qw_buffer_free(&raw);
        return qw_page_status_to_core(status, report, "page/open_failed");
    }
    page_count = qwpage_reader_count(document);
    if (page_count == 0u) {
        qwpage_reader_close(document);
        qw_buffer_free(&raw);
        if (report != NULL) {
            qw_report_add_error(report, QW_STATUS_ERR_EMPTY, "page/no_pages",
                                "the page container has no pages");
        }
        return QW_STATUS_ERR_EMPTY;
    }

    status = qw_document_builder_set_source(builder, format, raw.size, path);
    if (status != QW_STATUS_OK) {
        qwpage_reader_close(document);
        qw_buffer_free(&raw);
        return status;
    }
    status = qw_document_builder_enable_view(builder, QW_VIEW_FIXED);
    if (status != QW_STATUS_OK) {
        qwpage_reader_close(document);
        qw_buffer_free(&raw);
        return status;
    }
    first_page = 0u;
    last_page = page_count - 1u;
    if (options != NULL && options->has_page_range) {
        if (options->page_first > options->page_last ||
            options->page_first >= page_count) {
            qwpage_reader_close(document);
            qw_buffer_free(&raw);
            if (report != NULL) {
                qw_report_add_error(report, QW_STATUS_ERR_INVALID_ARGUMENT,
                                    "page/page_range",
                                    "the requested page range is outside the container");
            }
            return QW_STATUS_ERR_INVALID_ARGUMENT;
        }
        first_page = options->page_first;
        last_page = options->page_last < page_count ? options->page_last
                                                    : page_count - 1u;
    }
    arena = qw_document_builder_arena(builder);
    metadata = qw_document_builder_metadata(builder);
    if (metadata != NULL) {
        metadata->title = qw_arena_strdup(arena, qw_page_basename(path));
        metadata->page_count = last_page - first_page + 1u;
        metadata->has_page_count = 1;
    }

    for (page_index = first_page; page_index <= last_page; page_index++) {
        QwPageReaderImage image;

        memset(&image, 0, sizeof(image));
        status = qwpage_reader_image(document, page_index, &image);
        if (status != QWPAGE_READER_OK) {
            qwpage_reader_close(document);
            qw_buffer_free(&raw);
            return qw_page_status_to_core(status, report,
                                          "page/render_failed");
        }
        status = qw_page_add_image_page(
            builder, image.data, image.size, image.width, image.height,
            qw_page_media_type(format, image.name),
            image.name != NULL ? image.name : "");
        qwpage_reader_image_free(&image);
        if (status != QW_STATUS_OK) {
            qwpage_reader_close(document);
            qw_buffer_free(&raw);
            return status;
        }
    }

    if (report != NULL) {
        QwMetrics *metrics = qw_report_metrics(report);
        metrics->bytes_read = raw.size;
        metrics->pages = last_page - first_page + 1u;
        metrics->blocks = last_page - first_page + 1u;
    }
    qwpage_reader_close(document);
    qw_buffer_free(&raw);
    return QW_STATUS_OK;
}

/* -------------------------------------------------------------- provider --- */

static const QwProvider qw_page_provider_descriptor = {
    "page",
    "1",
    qw_page_formats,
    sizeof(qw_page_formats) / sizeof(qw_page_formats[0]),
    qw_page_extensions,
    sizeof(qw_page_extensions) / sizeof(qw_page_extensions[0]),
    {QW_VIEW_MASK(QW_VIEW_FIXED), QW_TIER_T2, QW_QUALITY_B, 0, qw_page_read},
    {NULL, 0, QW_VIEW_MASK(QW_VIEW_FIXED), QW_VIEW_MASK(QW_VIEW_FIXED), 0,
     QW_TIER_T3, QW_QUALITY_C, NULL},
    {0, 0, 0, 0, 0, 0, 0},
    {"corpus/quirewise-page/page@1.0", NULL, 0, "reports/quirewise-page/page.json"},
    qw_page_magic,
    sizeof(qw_page_magic) / sizeof(qw_page_magic[0])};

const QwProvider *quirewise_page_provider(void) {
    return &qw_page_provider_descriptor;
}

QwStatus quirewise_page_register(QwError *error) {
    return qw_registry_register(&qw_page_provider_descriptor, error);
}

