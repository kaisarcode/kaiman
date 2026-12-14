/**
 * assets.h - Private desktop asset handling.
 *
 * Author:  KaisarCode
 * Website: https://kaisarcode.com
 * License: https://www.gnu.org/licenses/lgpl-3.0.html
 */

#ifndef KC_KAIMAN_ASSETS_H
#define KC_KAIMAN_ASSETS_H

char *kc_assets_open(void);
void kc_assets_close(char *directory);
char *kc_assets_path(const char *directory, const char *name);
char *kc_assets_url(const char *directory, const char *name);

#endif
