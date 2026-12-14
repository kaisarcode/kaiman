/**
 * assets.c - Embedded desktop assets for kaiman.
 *
 * Author:  KaisarCode
 * Website: https://kaisarcode.com
 * License: https://www.gnu.org/licenses/lgpl-3.0.html
 */

#include "assets.h"

#include "libkaiman.h"

#include "util.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <unistd.h>
#endif

/**
 * Resolve a child of the application's private state directory.
 * @param name Child filename.
 * @return Owned path, or NULL on failure.
 */
static char *assets_state_path(const char *name) {
    char *base = kc_util_pid_path();
    char *end;
    char *path = NULL;

    if (base == NULL) return NULL;
    end = strrchr(base, '/');
    if (end != NULL) {
        *end = '\0';
        path = kc_assets_path(base, name);
    }
    free(base);
    return path;
}

/**
 * Report whether one byte is safe without percent encoding in a file URL.
 * @param value Byte value.
 * @return 1 when safe, 0 otherwise.
 */
static int url_byte_safe(unsigned char value) {
    if (value >= 'a' && value <= 'z') return 1;
    if (value >= 'A' && value <= 'Z') return 1;
    if (value >= '0' && value <= '9') return 1;
    if (value == '/' || value == ':' || value == '.' || value == '_') {
        return 1;
    }
    if (value == '-' || value == '~') return 1;
    return 0;
}

/**
 * Append one absolute path as a trusted file URL.
 * @param buffer Open buffer.
 * @param path Absolute path to the local asset.
 * @return KC_KAIMAN_OK or an error status.
 */
static int append_file_url(kc_buffer_t *buffer, const char *path) {
    const unsigned char *cursor;
    int result;

#ifdef _WIN32
    result = kc_buffer_text(buffer, "file:///");
#else
    result = kc_buffer_text(buffer, "file://");
#endif
    if (result != KC_KAIMAN_OK) return result;
    for (cursor = (const unsigned char *)path; *cursor != '\0'; cursor++) {
        unsigned char value = *cursor;

        if (value == '\\') value = '/';
        if (url_byte_safe(value)) {
            result = kc_buffer_append(buffer, &value, 1U);
        } else {
            result = kc_buffer_format(buffer, "%%%02X", (unsigned int)value);
        }
        if (result != KC_KAIMAN_OK) return result;
    }
    return KC_KAIMAN_OK;
}

typedef struct {
    const char *name;
    const unsigned char *data;
    size_t size;
} kc_gui_asset_t;

#include "gui-assets.inc"

/**
 * Resolve an embedded asset in the private runtime directory.
 * @param directory Private runtime directory.
 * @param name Asset filename.
 * @return Owned path, or NULL on failure.
 */
char *kc_assets_path(const char *directory, const char *name) {
    size_t length = strlen(directory) + strlen(name) + 2U;
    char *path = malloc(length);

    if (path != NULL) (void)snprintf(path, length, "%s/%s", directory, name);
    return path;
}

/**
 * Remove the temporary files after the web view and tray close.
 * @param directory Private runtime directory, or NULL.
 * @return void
 */
void kc_assets_close(char *directory) {
    size_t index;

    if (directory == NULL) return;
    for (index = 0U; index < sizeof(gui_assets) / sizeof(gui_assets[0]);
        index++) {
        char *path = kc_assets_path(directory, gui_assets[index].name);

        if (path != NULL) {
            (void)remove(path);
            free(path);
        }
    }
#ifdef _WIN32
    (void)RemoveDirectoryA(directory);
#else
    (void)rmdir(directory);
#endif
    free(directory);
}

/**
 * Materialize the embedded UI in a new, private directory for this run.
 * @return Owned directory, or NULL on failure.
 */
char *kc_assets_open(void) {
    char *directory;
    size_t index;

#ifdef _WIN32
    char name[64];
    unsigned int attempt;

    for (attempt = 0U; attempt < 16U; attempt++) {
        (void)snprintf(name, sizeof(name), "gui-%llu-%lu-%u",
            kc_util_process_id(), (unsigned long)GetTickCount(), attempt);
        directory = assets_state_path(name);
        if (directory == NULL) return NULL;
        if (CreateDirectoryA(directory, NULL)) break;
        free(directory);
    }
    if (attempt == 16U) return NULL;
#else
    directory = assets_state_path("gui-XXXXXX");
    if (directory == NULL || mkdtemp(directory) == NULL) {
        free(directory);
        return NULL;
    }
#endif
    for (index = 0U; index < sizeof(gui_assets) / sizeof(gui_assets[0]);
        index++) {
        const kc_gui_asset_t *asset = &gui_assets[index];
        char *path = kc_assets_path(directory, asset->name);
        int ok = path != NULL &&
            kc_util_write_private(path, asset->data, asset->size);

        free(path);
        if (ok == 0) {
            kc_assets_close(directory);
            return NULL;
        }
    }
    return directory;
}

/**
 * Resolve the file URL of the embedded GUI entry document.
 * @param directory Private runtime directory.
 * @param name HTML asset filename.
 * @return Owned URL, or NULL on failure.
 */
char *kc_assets_url(const char *directory, const char *name) {
    kc_buffer_t *url = NULL;
    char *path = kc_assets_path(directory, name);
    char *result = NULL;

    if (path == NULL) return NULL;
    if (kc_buffer_open(&url) == KC_KAIMAN_OK &&
        append_file_url(url, path) == KC_KAIMAN_OK) {
        result = kc_util_strdup(kc_buffer_value(url));
    }
    kc_buffer_close(url);
    free(path);
    return result;
}
