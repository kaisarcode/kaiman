# CLI

```sh
kaiman -h
kaiman --help
kaiman -v
kaiman --version

kaiman add local-opencode adapter=opencode-local
kaiman add local-codex adapter=codex-local
kaiman list
kaiman edit local-opencode timeout=120
kaiman remove local-opencode

kaiman conf
kaiman set address=0.0.0.0
kaiman set address=127.0.0.1:49380
kaiman set port=1234
kaiman start
kaiman status
kaiman stop
kaiman gui
kaiman install
kaiman install "$HOME/bin"
kaiman uninstall
kaiman uninstall "$HOME/bin"
kaiman gui install
kaiman gui uninstall
```

`add` and `edit` accept the service keys `display-name`, `adapter`, `url`,
`env`, `token-command`, `scheme`, `user` and `timeout`. New services default to
`scheme=none`; supply `scheme=bearer` or `scheme=basic` when a credential is
used. `list` prints the effective value of every public field, even when the
saved section omits it: the service name for `display-name`, the adapter default
for `url`, `auto` or `local` for local adapters, and `none` for unused
credential sources. `conf` (or `config`) lists public gateway values as
`key: value`, including the address and configuration path; it never prints
credentials.
`set` accepts `key=value` pairs. The `address` key changes the host or the full
`host:port`; a host without a port keeps the saved port. The `port` key changes
only the port and keeps the host. Neither command starts the gateway. `start`
launches it as a detached process, `status` prints its state and address, and
`stop` terminates it. `gui` opens a native WebView manager backed by the same
public library API.
The manager lists services and provides add, edit, remove, start, stop, status
and listen-address controls. It is available only in builds with
`libwvw`; elsewhere the command reports that the GUI is unavailable and exits
with status 1. On Windows, libwvw uses
`$XDG_DATA_HOME/webview2-runtime/msedgewebview2.exe` when present, or
`%LOCALAPPDATA%\KaisarCode\webview2-runtime\msedgewebview2.exe`, then falls back
to the installed runtime. `KC_WEBVIEW2_DIR` overrides that default. The runtime
is not placed in `bin/`, which is a distribution directory. See
[WebView2 runtime requirements](../lib/kaisarcode/libwvw.c/doc/webview2-runtime.md)
for the full Windows and Wine checklist.

Wine does not provide WebView2. Download the x64 Fixed Version Runtime CAB from
the [WebView2 download page](https://developer.microsoft.com/microsoft-edge/webview2/)
and extract it into the shared user-data directory:

```sh
runtime="${XDG_DATA_HOME:-$HOME/.local/share}/webview2-runtime"
mkdir -p "$runtime"
cabextract -d "$runtime" Microsoft.WebView2.FixedVersionRuntime.*.x64.cab
fixed=$(find "$runtime" -mindepth 1 -maxdepth 1 -type d \
    -name 'Microsoft.WebView2.FixedVersionRuntime.*' | head -n 1)
mv "$fixed"/* "$runtime"/
rmdir "$fixed"
wine bin/windows/x86_64/kaiman.exe gui
```

The CAB uses a versioned subdirectory; move its contents up so
`$runtime/msedgewebview2.exe` exists. That directory is shared with other
projects, so nothing is copied into `bin/`.
To keep the runtime elsewhere, set `KC_WEBVIEW2_DIR` to the Windows path Wine
exposes, for example `Z:\home\USER\.local\share\webview2-runtime`. Adjust the
`Z:` path when the prefix uses another drive mapping.

## Test connection

The desktop service editor provides a Test connection button beside Save.
The check uses the current form, including unsaved connection settings and
credentials, and displays the model count or an error below the buttons.
It works while the gateway is stopped. It does not send an inference request
or save the service.

## System tray

The system tray uses dedicated padded icons. The icon is grayscale while the
gateway is stopped and colored while it is running. The tray follows the
gateway state, including changes made through the CLI.

## API endpoints

Open the API endpoints dialog using the code icon in the Gateway panel.
The dialog shows the configured API base URL and endpoint paths. Copy buttons
copy full HTTP URLs, using `127.0.0.1` for IPv4 wildcard listeners and `[::1]`
for IPv6 wildcard listeners. Specific interface addresses remain unchanged.
The base URL includes `/v1`; the health endpoint is at `/health` on the origin.
Restart a running gateway after saving a new listen address to apply it.

## Service status

The service list shows a green dot when model discovery succeeds and a gray
dot when a check fails or has not finished. The tooltip reports the last
result and model count or error. Saved services are checked independently
at startup and 30 seconds after each completed check, including while the
gateway is stopped. Edits invalidate the previous result. Automatic checks
cap the configured upstream timeout at ten seconds per operation and do not
send inference requests or modify credentials.

## Command-line installation

Run `kaiman install [DIRECTORY]` to install the executable without opening
a window. The default is `~/.local/bin` on Unix and
`%LOCALAPPDATA%\Programs\kaiman` on Windows. A supplied directory is created
if needed. The command prints the installed executable path to standard output
and a confirmation to standard error. It does not change PATH, register a menu
entry, or modify configuration. Windows
desktop builds also copy the bundled WebView2 loader. Run `kaiman gui` from
the installed location to open the graphical manager on supported builds.

Run `kaiman uninstall [DIRECTORY]` to remove a recorded installation without
changing configuration. It confirms removal or reports that no installation
was found. With no directory, it removes the default terminal
installation if present, or the registered desktop installation otherwise.
With a directory, it removes only the recorded installation at that path.
The terminal installer keeps a private receipt so manually copied or replaced
executables are not removed. On Windows, run it from the package after
closing the installed copy. Shared terminal runtime files are retained.

## Desktop installation

Run `kaiman gui install` from a Linux or Windows desktop build to register the
application in the desktop menu. From the extracted package directory,
`./installer` on Linux or `installer.exe` on Windows opens the same installer.
The default installation directory is
`~/.local/opt/kaisarcode/kaiman` on Linux and
`%LOCALAPPDATA%\kaisarcode\kaiman` on Windows. On Linux, the category defaults
to Programming (`Development`). On Windows, the editable Start Menu folder
defaults to Development. The entry launches `kaiman gui`, and existing
configuration and credentials are left unchanged.
The installed directory is recorded in `install.path` under the private state
directory (`$XDG_STATE_HOME/kaiman` or `$HOME/.local/state/kaiman`).
Only one installation per user is allowed. Running a newer binary offers an
Update action for the registered directory, without requiring uninstallation.

## Software updates

The installed desktop application checks GitHub releases at startup, including
pre-releases. A download icon appears beside the installed version when a newer
release is available for the current platform. Open the update dialog and
confirm the update to download and verify the release.

If an older updater expects a separate installer, extract the new desktop
package and run `kaiman gui install` to update the registered installation.

The update uses the registered installation directory and preserves the menu
entry, configuration, credentials and session state. It stops the application
and gateway before replacing runtime files, retains a temporary backup for
rollback, and opens the application again. The gateway can be started from the
updated application.

Updates require numeric release tags such as `v0.1.1` and a compatible ZIP
asset with a SHA-256 digest published by GitHub. Portable builds do not update
the registered installation. If rollback cannot restore a runtime file,
the backup remains in the private state directory.

## Desktop uninstallation

Run `kaiman gui uninstall` from the installed directory or a desktop build.
From either directory, `./uninstaller` on Linux or `uninstaller.exe` on Windows
opens the same uninstaller when the launcher is present. The registered
installation path is read from `install.path`.
If no desktop installation is registered, the dialog offers to remove a
matching copy in the default terminal installation directory. Custom terminal
directories are removed with `kaiman uninstall DIRECTORY`.
The uninstaller stops the GUI and gateway, removes the menu entry, and
removes the installed runtime files. The directory is removed if empty.
Configuration, credentials and local session references are retained by
default and can be removed using the optional checkbox. Provider-side
sessions and external agent credentials are left unchanged. On Windows,
runtime cleanup is deferred until the process exits. The installation
record is removed after runtime cleanup.
