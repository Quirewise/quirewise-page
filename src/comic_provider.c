#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "quirewise/core/core.h"
#include "quirewise/comic/comic.h"

#include "comic_reader.h"

/* --------------------------------------------------------------- formats --- */

static const char *const qw_comic_formats[] = {"cbz", "cbt", "cb7", "cbr"};

static const QwExtension qw_comic_extensions[] = {
    {".cbz", "cbz"}, {".cbt", "cbt"}, {".cb7", "cb7"}, {".cbr", "cbr"}};

static const uint8_t qw_magic_rar[] = {'R', 'a', 'r', '!'};
static const uint8_t qw_magic_7z[] = {'7', 'z', 0xBCu, 0xAFu, 0x27u, 0x1Cu};

static const QwMagic qw_comic_magic[] = {
    {qw_magic_rar, sizeof(qw_magic_rar), 0, "cbr", 95},
    {qw_magic_7z, sizeof(qw_magic_7z), 0, "cb7", 95}};

/* ---------------------------------------------------------------- helpers --- */

static const char *qw_comic_basename(const char *path) {
    const char *slash;
    const char *backslash;
    const char *base;
    if (path == NULL) {
        return "comic";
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
    return base[0] != '\0' ? base : "comic";
}

static int qw_comic_ends_with(const char *name, const char *suffix) {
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

static const char *qw_comic_media_type(const char *name) {
    if (qw_comic_ends_with(name, ".png")) {
        return "image/png";
    }
    if (qw_comic_ends_with(name, ".jpg") || qw_comic_ends_with(name, ".jpeg")) {
        return "image/jpeg";
    }
    if (qw_comic_ends_with(name, ".gif")) {
        return "image/gif";
    }
    if (qw_comic_ends_with(name, ".webp")) {
        return "image/webp";
    }
    if (qw_comic_ends_with(name, ".bmp")) {
        return "image/bmp";
    }
    if (qw_comic_ends_with(name, ".tif") || qw_comic_ends_with(name, ".tiff")) {
        return "image/tiff";
    }
    return "application/octet-stream";
}

static int qw_comic_status_to_core(int reader_status, QwReport *report,
                                   const char *code) {
    QwStatus status;
    switch (reader_status) {
    case QWCOMIC_READER_INVALID_ARGUMENT:
        status = QW_STATUS_ERR_INVALID_ARGUMENT;
        break;
    case QWCOMIC_READER_OUT_OF_MEMORY:
        status = QW_STATUS_ERR_OUT_OF_MEMORY;
        break;
    case QWCOMIC_READER_FORMAT:
        status = QW_STATUS_ERR_FORMAT;
        break;
    case QWCOMIC_READER_UNSUPPORTED:
        status = QW_STATUS_ERR_UNSUPPORTED;
        break;
    case QWCOMIC_READER_RESOURCE_LIMIT:
        status = QW_STATUS_ERR_RESOURCE_LIMIT;
        break;
    case QWCOMIC_READER_EXTRACT:
        status = QW_STATUS_ERR_DECODE;
        break;
    default:
        status = QW_STATUS_ERR_INTERNAL;
        break;
    }
    if (report != NULL) {
        qw_report_add_error(report, status, code,
                            "the comic reader rejected the input");
    }
    return status;
}

/* ------------------------------------------------------------------ read --- */

static int qw_comic_read(const QwProvider *provider, QwSource *source,
                         const QwReadOptions *options,
                         QwDocumentBuilder *builder, QwReport *report) {
    QwBuffer raw;
    QwLimits limits;
    QwError error;
    QwArena *arena;
    QwMetadata *metadata;
    void *archive = NULL;
    size_t page_count;
    size_t page_index;
    const char *format;
    const char *path;
    const char *title;
    int status;

    (void)provider;
    if (options != NULL && options->has_page_range) {
        if (report != NULL) {
            qw_report_add_error(report, QW_STATUS_ERR_UNSUPPORTED,
                                "comic/page_range_unsupported",
                                "comic containers are read as a whole; a page range is not implemented");
        }
        return QW_STATUS_ERR_UNSUPPORTED;
    }
    format = options != NULL && options->format_hint != NULL
                 ? options->format_hint
                 : "cbz";
    path = options != NULL ? options->source_path : NULL;
    title = qw_comic_basename(path);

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
    status = qwcomic_reader_open(raw.data, raw.size, format,
                                 options != NULL ? options->password : NULL,
                                 &archive);
    if (status != QWCOMIC_READER_OK) {
        qw_buffer_free(&raw);
        return qw_comic_status_to_core(status, report, "comic/open_failed");
    }
    page_count = qwcomic_reader_page_count(archive);
    if (page_count == 0u) {
        qwcomic_reader_close(archive);
        qw_buffer_free(&raw);
        if (report != NULL) {
            qw_report_add_error(report, QW_STATUS_ERR_EMPTY,
                                "comic/no_pages",
                                "the comic container has no image pages");
        }
        return QW_STATUS_ERR_EMPTY;
    }

    status = qw_document_builder_set_source(builder, format, raw.size, path);
    if (status != QW_STATUS_OK) {
        qwcomic_reader_close(archive);
        qw_buffer_free(&raw);
        return status;
    }
    status = qw_document_builder_enable_view(builder, QW_VIEW_FIXED);
    if (status != QW_STATUS_OK) {
        qwcomic_reader_close(archive);
        qw_buffer_free(&raw);
        return status;
    }
    arena = qw_document_builder_arena(builder);
    metadata = qw_document_builder_metadata(builder);
    if (metadata != NULL) {
        metadata->title = qw_arena_strdup(arena, title);
        metadata->page_count = page_count;
        metadata->has_page_count = 1;
    }

    for (page_index = 0; page_index < page_count; page_index++) {
        QwComicReaderInfo info;
        uint8_t *page_data = NULL;
        size_t page_size = 0u;
        uint32_t width = 0u;
        uint32_t height = 0u;
        double page_width;
        double page_height;
        QwFixedPage *page;
        QwFixedBlock *block;
        size_t zero = 0u;

        memset(&info, 0, sizeof(info));
        status = qwcomic_reader_page_info(archive, page_index, &info);
        if (status != QWCOMIC_READER_OK) {
            qwcomic_reader_close(archive);
            qw_buffer_free(&raw);
            return qw_comic_status_to_core(status, report,
                                           "comic/page_info_failed");
        }
        status = qwcomic_reader_read_page(archive, page_index, &page_data,
                                          &page_size, &width, &height);
        if (status != QWCOMIC_READER_OK) {
            qwcomic_reader_info_free(&info);
            qwcomic_reader_close(archive);
            qw_buffer_free(&raw);
            return qw_comic_status_to_core(status, report,
                                           "comic/page_read_failed");
        }
        page_width = width > 0u ? (double)width : 612.0;
        page_height = height > 0u ? (double)height : 792.0;
        page = qw_builder_add_fixed_page(builder, page_width, page_height, 0);
        if (page == NULL) {
            qwcomic_reader_page_free(page_data);
            qwcomic_reader_info_free(&info);
            qwcomic_reader_close(archive);
            qw_buffer_free(&raw);
            return QW_STATUS_ERR_OUT_OF_MEMORY;
        }
        if (page_data != NULL && page_size > 0u) {
            uint8_t *copy = (uint8_t *)qw_arena_alloc(arena, page_size, 1);
            if (copy == NULL) {
                qwcomic_reader_page_free(page_data);
                qwcomic_reader_info_free(&info);
                qwcomic_reader_close(archive);
                qw_buffer_free(&raw);
                return QW_STATUS_ERR_OUT_OF_MEMORY;
            }
            memcpy(copy, page_data, page_size);
            block = qw_fixed_page_add_block(page, QW_FIXED_IMAGE);
            if (block == NULL) {
                qwcomic_reader_page_free(page_data);
                qwcomic_reader_info_free(&info);
                qwcomic_reader_close(archive);
                qw_buffer_free(&raw);
                return QW_STATUS_ERR_OUT_OF_MEMORY;
            }
            block->bbox.x0 = 0.0;
            block->bbox.y0 = 0.0;
            block->bbox.x1 = page_width;
            block->bbox.y1 = page_height;
            block->confidence = 0.99;
            block->has_confidence = 1;
            block->image.data = copy;
            block->image.size = page_size;
            block->image.pixel_width = width;
            block->image.pixel_height = height;
            block->image.media_type =
                qw_arena_strdup(arena, qw_comic_media_type(info.name));
            block->image.name = qw_arena_strdup(arena, info.name);
            if (block->image.media_type == NULL || block->image.name == NULL) {
                qwcomic_reader_page_free(page_data);
                qwcomic_reader_info_free(&info);
                qwcomic_reader_close(archive);
                qw_buffer_free(&raw);
                return QW_STATUS_ERR_OUT_OF_MEMORY;
            }
            (void)qw_fixed_page_set_reading_order(page, &zero, 1u, 0.99, 1);
        }
        qwcomic_reader_page_free(page_data);
        qwcomic_reader_info_free(&info);
    }

    if (report != NULL) {
        QwMetrics *metrics = qw_report_metrics(report);
        metrics->bytes_read = raw.size;
        metrics->pages = page_count;
        metrics->blocks = page_count;
    }
    qwcomic_reader_close(archive);
    qw_buffer_free(&raw);
    return QW_STATUS_OK;
}

/* -------------------------------------------------------------- provider --- */

static const QwProvider qw_comic_provider_descriptor = {
    "comic",
    "1",
    qw_comic_formats,
    sizeof(qw_comic_formats) / sizeof(qw_comic_formats[0]),
    qw_comic_extensions,
    sizeof(qw_comic_extensions) / sizeof(qw_comic_extensions[0]),
    {QW_VIEW_MASK(QW_VIEW_FIXED), QW_TIER_T2, QW_QUALITY_B, 0, qw_comic_read},
    {NULL, 0, QW_VIEW_MASK(QW_VIEW_FIXED), QW_VIEW_MASK(QW_VIEW_FIXED), 0,
     QW_TIER_T3, QW_QUALITY_C, NULL},
    {0, 0, 0, 0, 0, 0, 0},
    {"corpus/quirewise-page/comic@1.0", NULL, 0, "reports/quirewise-page/comic.json"},
    qw_comic_magic,
    sizeof(qw_comic_magic) / sizeof(qw_comic_magic[0])};

const QwProvider *quirewise_comic_provider(void) {
    return &qw_comic_provider_descriptor;
}

QwStatus quirewise_comic_register(QwError *error) {
    return qw_registry_register(&qw_comic_provider_descriptor, error);
}


