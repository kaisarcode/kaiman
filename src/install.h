/**
 * install.h - Desktop installation commands for kaiman.
 *
 * Author:  KaisarCode
 * Website: https://kaisarcode.com
 * License: https://www.gnu.org/licenses/lgpl-3.0.html
 */

#ifndef KC_KAIMAN_INSTALL_H
#define KC_KAIMAN_INSTALL_H

/**
 * Run desktop installation, removal, or staged replacement.
 * @param uninstall Open the removal dialog.
 * @param staged Apply a verified staged update without the dialog.
 * @return 0 on success or cancellation, otherwise 1.
 */
int kc_kaiman_install_run(int uninstall, int staged);

#endif
