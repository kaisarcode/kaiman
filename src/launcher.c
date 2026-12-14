/**
 * launcher.c - Native launcher for a Kaiman desktop command.
 * Summary: Runs the selected GUI action from the sibling executable.
 *
 * Author:  KaisarCode
 * Website: https://kaisarcode.com
 * License: https://www.gnu.org/licenses/lgpl-3.0.html
 */

#ifdef _WIN32
#include <windows.h>
#include <wchar.h>

/**
 * Open the selected Kaiman dialog without a console window.
 * @param instance Current module instance.
 * @param previous Unused previous instance.
 * @param command Unused launcher arguments.
 * @param show Unused window display hint.
 * @return 0 on launch, otherwise 1.
 */
int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command,
    int show) {
    wchar_t executable[32768];
    wchar_t arguments[] = L"kaiman.exe gui " KC_KAIMAN_LAUNCH_WIDE_COMMAND;
    const wchar_t name[] = L"kaiman.exe";
    wchar_t *separator;
    DWORD length;
    STARTUPINFOW startup = {0};
    PROCESS_INFORMATION process = {0};

    (void)instance;
    (void)previous;
    (void)command;
    (void)show;
    length = GetModuleFileNameW(NULL, executable, ARRAYSIZE(executable));
    if (length == 0 || length >= ARRAYSIZE(executable)) goto failed;
    separator = wcsrchr(executable, L'\\');
    if (separator == NULL ||
        ARRAYSIZE(executable) - (size_t)(separator + 1 - executable) <
        ARRAYSIZE(name)) goto failed;
    wmemcpy(separator + 1, name, ARRAYSIZE(name));

    startup.cb = sizeof(startup);
    if (CreateProcessW(executable, arguments, NULL, NULL, FALSE,
        CREATE_NO_WINDOW, NULL, NULL, &startup, &process)) {
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return 0;
    }

failed:
    (void)MessageBoxW(NULL, L"Could not start kaiman.exe next to this launcher.",
        L"kaiman", MB_OK | MB_ICONERROR);
    return 1;
}
#else
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/**
 * Replace this launcher with the selected Kaiman dialog.
 * @return 1 if the sibling executable cannot be launched.
 */
int main(void) {
    char executable[PATH_MAX];
    const char name[] = "kaiman";
    char *separator;
    ssize_t length;

    length = readlink("/proc/self/exe", executable, sizeof(executable) - 1U);
    if (length <= 0 || (size_t)length >= sizeof(executable) - 1U) goto failed;
    executable[length] = '\0';
    separator = strrchr(executable, '/');
    if (separator == NULL ||
        sizeof(executable) - (size_t)(separator + 1 - executable) <
        sizeof(name)) goto failed;
    memcpy(separator + 1, name, sizeof(name));
    execl(executable, executable, "gui", KC_KAIMAN_LAUNCH_COMMAND, (char *)NULL);

failed:
    fprintf(stderr, "kaiman: could not start kaiman next to this launcher\n");
    return 1;
}
#endif
