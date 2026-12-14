/**
 * deploy.c - Executable deployment for kaiman.
 * Summary: Provides file operations shared by both installers.
 *
 * Author:  KaisarCode
 * Website: https://kaisarcode.com
 * License: https://www.gnu.org/licenses/lgpl-3.0.html
 */

#ifndef _WIN32
#define _XOPEN_SOURCE 700
#endif

#include "deploy.h"
#include "libkaiman.h"
#include "util.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

/**
 * Join a directory and relative path.
 * @param directory Base directory.
 * @param name Relative path.
 * @return Owned path, or NULL on failure.
 */
char *kc_deploy_join(const char *directory, const char *name) {
    size_t length = strlen(directory) + strlen(name) + 2U;
    char *path = (char *)malloc(length);

    if (path != NULL) (void)snprintf(path, length, "%s/%s", directory, name);
    return path;
}

/**
 * Create one directory or accept an existing directory.
 * @param path Directory path.
 * @return 1 on success, otherwise 0.
 */
static int deploy_mkdir(const char *path) {
    struct stat info;

    if (stat(path, &info) == 0) return S_ISDIR(info.st_mode);
#ifdef _WIN32
    return _mkdir(path) == 0;
#else
    return mkdir(path, 0755) == 0;
#endif
}

/**
 * Create a directory and its parents.
 * @param path Destination directory path.
 * @return 1 on success, otherwise 0.
 */
int kc_deploy_directory(const char *path) {
    char *copy;
    char *cursor;
    int result = 1;

    if (path == NULL || *path == '\0') return 0;
    copy = kc_util_strdup(path);
    if (copy == NULL) return 0;
    for (cursor = copy + 1; *cursor != '\0'; cursor++) {
#ifdef _WIN32
        if (*cursor == '\\') *cursor = '/';
        if (*cursor == '/' && cursor == copy + 2 && copy[1] == ':') continue;
#endif
        if (*cursor != '/') continue;
        *cursor = '\0';
        if (*copy != '\0' && !deploy_mkdir(copy)) result = 0;
        *cursor = '/';
        if (!result) break;
    }
    if (result) result = deploy_mkdir(copy);
    free(copy);
    return result;
}

/**
 * Copy one runtime file without truncating the source.
 * @param from Source file path.
 * @param directory Destination directory.
 * @param name Relative runtime filename.
 * @return 1 on success, otherwise 0.
 */
int kc_deploy_copy(const char *from, const char *directory,
    const char *name) {
    char *to = kc_deploy_join(directory, name);
    struct stat src;
    int result = 0;
#ifndef _WIN32
    struct stat dst;
#endif

    if (from == NULL || to == NULL || stat(from, &src) != 0 ||
        !S_ISREG(src.st_mode)) goto done;
#ifdef _WIN32
    {
        char a[32768];
        char b[32768];
        DWORD na = GetFullPathNameA(from, sizeof(a), a, NULL);
        DWORD nb = GetFullPathNameA(to, sizeof(b), b, NULL);

        if (na == 0 || nb == 0 || na >= sizeof(a) || nb >= sizeof(b)) {
            goto done;
        }
        if (_stricmp(a, b) == 0) result = 1;
        else result = CopyFileA(from, to, FALSE) != 0;
    }
#else
    if (stat(to, &dst) == 0 && src.st_dev == dst.st_dev &&
        src.st_ino == dst.st_ino) {
        result = 1;
    } else {
        char *temp = kc_deploy_join(directory, ".kaiman-copy-XXXXXX");
        int fd = temp != NULL ? mkstemp(temp) : -1;
        FILE *in = fopen(from, "rb");
        FILE *out = fd >= 0 ? fdopen(fd, "wb") : NULL;
        char buffer[32768];
        size_t count;

        if (out == NULL && fd >= 0) close(fd);
        if (in != NULL && out != NULL) {
            result = 1;
            while ((count = fread(buffer, 1U, sizeof(buffer), in)) != 0U) {
                if (fwrite(buffer, 1U, count, out) != count) {
                    result = 0;
                    break;
                }
            }
            if (ferror(in) || fflush(out) != 0 ||
                fchmod(fd, src.st_mode & 0777) != 0) result = 0;
        }
        if (in != NULL) fclose(in);
        if (out != NULL && fclose(out) != 0) result = 0;
        if (result && rename(temp, to) != 0) result = 0;
        if (temp != NULL) remove(temp);
        free(temp);
    }
#endif

done:
    free(to);
    return result;
}

/**
 * Get the executable filename for a terminal installation.
 * @return Platform filename.
 */
const char *kc_deploy_executable_name(void) {
#ifdef _WIN32
    return "kaiman.exe";
#else
    return "kaiman";
#endif
}

/**
 * Resolve the standard per-user terminal installation directory.
 * @return Owned directory, or NULL if unavailable.
 */
char *kc_deploy_terminal_directory(void) {
#ifdef _WIN32
    const char *home = getenv("LOCALAPPDATA");
    const char *relative = "Programs/kaiman";
#else
    const char *home = getenv("HOME");
    const char *relative = ".local/bin";
#endif

    return home != NULL && *home != '\0' ? kc_deploy_join(home, relative) : NULL;
}

/**
 * Normalize an installation directory for ownership checks.
 * @param directory Directory path.
 * @return Owned absolute directory path, or NULL on failure.
 */
char *kc_deploy_canonical(const char *directory) {
#ifdef _WIN32
    DWORD capacity = GetFullPathNameA(directory, 0, NULL, NULL);
    char *path = capacity != 0 ? (char *)malloc(capacity) : NULL;
    DWORD length;

    if (path == NULL) return NULL;
    length = GetFullPathNameA(directory, capacity, path, NULL);
    if (length == 0 || length >= capacity) {
        free(path);
        return NULL;
    }
    while (length > 3U && path[length - 1U] == '\\') path[--length] = '\0';
    for (DWORD index = 0; index < length; index++) {
        if (path[index] >= 'A' && path[index] <= 'Z') path[index] += 'a' - 'A';
    }
    return path;
#else
    return realpath(directory, NULL);
#endif
}

/**
 * Extend a fingerprint with more bytes.
 * @param hash Previous fingerprint.
 * @param bytes Data to include.
 * @param length Byte count.
 * @return Updated fingerprint.
 */
static uint64_t deploy_fingerprint(uint64_t hash, const void *bytes, size_t length) {
    const unsigned char *byte = (const unsigned char *)bytes;
    size_t index;

    for (index = 0U; index < length; index++) {
        hash = (hash ^ byte[index]) * UINT64_C(1099511628211);
    }
    return hash;
}

/**
 * Resolve a receipt for a canonical installation directory.
 * @param canonical Canonical directory name.
 * @return Owned receipt path, or NULL on failure.
 */
static char *deploy_receipt_path(const char *canonical) {
    char filename[64];
    uint64_t hash = deploy_fingerprint(UINT64_C(14695981039346656037),
        canonical, strlen(canonical));
    char *state = kc_util_pid_path();
    char *end = state != NULL ? strrchr(state, '/') : NULL;
    char *receipt = NULL;

    if (end != NULL) {
        *end = '\0';
        (void)snprintf(filename, sizeof(filename), "terminal/%016" PRIx64 ".install", hash);
        receipt = kc_deploy_join(state, filename);
    }
    free(state);
    return receipt;
}

/**
 * Describe the directory and current installed executable in a receipt.
 * @param canonical Canonical installation directory.
 * @return Owned receipt text, or NULL on failure.
 */
static char *deploy_receipt_text(const char *canonical) {
    char *path = kc_deploy_join(canonical, kc_deploy_executable_name());
    FILE *file = path != NULL ? fopen(path, "rb") : NULL;
    uint64_t hash = UINT64_C(14695981039346656037);
    unsigned char bytes[32768];
    size_t count;
    char *receipt = NULL;
    kc_buffer_t *buffer = NULL;

    if (file != NULL) {
        while ((count = fread(bytes, 1U, sizeof(bytes), file)) != 0U) {
            hash = deploy_fingerprint(hash, bytes, count);
        }
        if (!ferror(file) && kc_buffer_open(&buffer) == KC_KAIMAN_OK &&
            kc_buffer_format(buffer, "%016" PRIx64 "\n%s\n", hash, canonical) ==
                KC_KAIMAN_OK) {
            receipt = kc_util_strdup(kc_buffer_value(buffer));
        }
        fclose(file);
    }
    kc_buffer_close(buffer);
    free(path);
    return receipt;
}

/**
 * Record the exact binary installed by the terminal command.
 * @param directory Installation directory.
 * @return 1 when the private receipt was saved, otherwise 0.
 */
int kc_deploy_terminal_record(const char *directory) {
    char *canonical = kc_deploy_canonical(directory);
    char *path = canonical != NULL ? deploy_receipt_path(canonical) : NULL;
    char *receipt = path != NULL ? deploy_receipt_text(canonical) : NULL;
    int success = receipt != NULL && kc_util_write_private(path, receipt, strlen(receipt));

    free(canonical);
    free(path);
    free(receipt);
    return success;
}

/**
 * Check a current installation against the saved receipt.
 * @param directory Installation directory.
 * @return 1 when the executable matches the receipt, otherwise 0.
 */
static int deploy_receipt_matches(const char *directory) {
    char *canonical = kc_deploy_canonical(directory);
    char *path = canonical != NULL ? deploy_receipt_path(canonical) : NULL;
    size_t length = 0U;
    char *saved = path != NULL ? kc_util_read_file(path, &length) : NULL;
    char *current = saved != NULL ? deploy_receipt_text(canonical) : NULL;
    int matches = current != NULL && strlen(current) == length &&
        memcmp(current, saved, length) == 0;

    free(canonical);
    free(path);
    free(saved);
    free(current);
    return matches;
}

/**
 * Identify a binary installed by the terminal flow.
 * @param directory Candidate installation directory.
 * @return 1 for a matching binary, 0 for none, -1 for an unsafe candidate.
 */
int kc_deploy_terminal_status(const char *directory) {
    char *path = kc_deploy_join(directory, kc_deploy_executable_name());
    char *marker = kc_deploy_join(directory, "kaiman.install");
    int status = -1;
#ifdef _WIN32
    DWORD attributes;
#else
    struct stat info;
#endif

    if (path == NULL || marker == NULL) goto done;
#ifdef _WIN32
    if (GetFileAttributesA(marker) != INVALID_FILE_ATTRIBUTES) goto done;
    {
        DWORD error = GetLastError();

        if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND) goto done;
    }
    attributes = GetFileAttributesA(path);
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        DWORD error = GetLastError();

        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) status = 0;
        goto done;
    }
    if (attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) goto done;
#else
    if (lstat(marker, &info) == 0 || errno != ENOENT) goto done;
    if (lstat(path, &info) != 0) {
        if (errno == ENOENT) status = 0;
        goto done;
    }
    if (!S_ISREG(info.st_mode)) goto done;
#endif
    if (deploy_receipt_matches(directory)) status = 1;

done:
    free(path);
    free(marker);
    return status;
}

/**
 * Remove a matching copy without modifying desktop state or shared data.
 * @param directory Terminal installation directory.
 * @return An error message, or NULL on success.
 */
const char *kc_deploy_terminal_remove(const char *directory) {
    int status = kc_deploy_terminal_status(directory);
    char *path;
    int removed;

    if (status == 0) return NULL;
    if (status < 0) return "Not a matching terminal installation.";
    path = kc_deploy_join(directory, kc_deploy_executable_name());
    if (path == NULL) return "Unable to resolve the installed executable.";
    removed = remove(path) == 0 || errno == ENOENT;
    free(path);
    if (removed) {
        char *canonical = kc_deploy_canonical(directory);
        char *receipt = canonical != NULL ? deploy_receipt_path(canonical) : NULL;
        int forgotten = receipt != NULL && (remove(receipt) == 0 || errno == ENOENT);

        free(canonical);
        free(receipt);
        return forgotten ? NULL : "Executable removed, but its receipt could not be cleared.";
    }
#ifdef _WIN32
    return "Close the installed copy and run uninstall from the package.";
#else
    return "Unable to remove the installed executable.";
#endif
}
