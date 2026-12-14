/**
 * deploy.h - Executable deployment for kaiman.
 * Summary: Provides file operations shared by both installers.
 *
 * Author:  KaisarCode
 * Website: https://kaisarcode.com
 * License: https://www.gnu.org/licenses/lgpl-3.0.html
 */

#ifndef KC_KAIMAN_DEPLOY_H
#define KC_KAIMAN_DEPLOY_H

/**
 * Join a directory and relative path.
 * @param directory Base directory.
 * @param name Relative path.
 * @return Owned path, or NULL on failure.
 */
char *kc_deploy_join(const char *directory, const char *name);

/**
 * Create a directory and its parents.
 * @param path Destination directory path.
 * @return 1 on success, otherwise 0.
 */
int kc_deploy_directory(const char *path);

/**
 * Copy one runtime file without truncating the source.
 * @param from Source file path.
 * @param directory Destination directory.
 * @param name Relative runtime filename.
 * @return 1 on success, otherwise 0.
 */
int kc_deploy_copy(const char *from, const char *directory,
    const char *name);

/**
 * Get the executable filename for a terminal installation.
 * @return Platform filename.
 */
const char *kc_deploy_executable_name(void);

/**
 * Resolve the standard per-user terminal installation directory.
 * @return Owned directory, or NULL if unavailable.
 */
char *kc_deploy_terminal_directory(void);

/**
 * Normalize an installation directory for ownership checks.
 * @param directory Directory path.
 * @return Owned absolute directory path, or NULL on failure.
 */
char *kc_deploy_canonical(const char *directory);

/**
 * Record the exact binary installed by the terminal command.
 * @param directory Installation directory.
 * @return 1 when the private receipt was saved, otherwise 0.
 */
int kc_deploy_terminal_record(const char *directory);

/**
 * Identify a binary installed by the terminal flow.
 * @param directory Candidate installation directory.
 * @return 1 for a matching binary, 0 for none, -1 for an unsafe candidate.
 */
int kc_deploy_terminal_status(const char *directory);

/**
 * Remove a matching copy without modifying desktop state or shared data.
 * @param directory Terminal installation directory.
 * @return An error message, or NULL on success.
 */
const char *kc_deploy_terminal_remove(const char *directory);

#endif
