# Build

Build the native target and its dependencies from the repository root:

```sh
make
make test
```

Run `make all` to build every supported target. For Windows tests under Wine:

```sh
make windows/x86_64
make test wine
```

For Valgrind memory checks on the native build:

```sh
make
make test valgrind
```

Tests use the existing build artifacts without rebuilding them.
`make test wine` requires Wine and a Windows cross-compiler. `make test valgrind`
requires Valgrind. Run `kcs` to validate the source and `make clean` when a full
rebuild is required.

## Dependencies

The manifest declares each Git dependency's repository URL, exact tag or
full commit ID, and relative checkout path. Run `make deps` to synchronize
the declared revisions and display their status. Normal builds synchronize
dependencies automatically before compiling the selected target.

The resolver requires Git and host CMake 3.19 or later for JSON parsing.
Existing checkouts retain their Git metadata. A locally available revision
does not require a network request. The resolver rejects local changes,
mismatched repositories and existing directories without Git metadata.

To change a dependency version, edit its `ref` in `manifest.json` and run
`make` or `make deps`. Dependencies are not upgraded to newer tags
automatically. The current dependency paths under `lib/kaisarcode` are
ignored by Git. The executable links the KCLib archives directly.

## Output

Each target produces the executable and embeddable C archive under `bin/`.
The separately built shared C library and its dependencies live in the target's
`sdk/` directory.

On Linux desktop targets, copy only the `kaiman` executable to run either
`kaiman --help` or `kaiman gui`. The GUI and tray assets are embedded; Kaiman
opens them from its private state directory while the GUI runs. The Windows
GUI requires the WebView2 loader shipped with its desktop package.
WASM is unavailable because libnetl.c does not support it.

## Distribution

Package previously built targets with `zip`:

```sh
make dist
make dist linux/x86_64
make dist windows/x86_64
make dist all
```

The default target is the native platform. Specify one or more targets to
package selected builds, or use `all` to package every already built target.
Missing builds are skipped with `all`. Explicit targets must already be built.

Each archive contains a top-level `kaiman/` directory with the executable,
or the `kaiman.app` bundle on iOS and iOS Simulator. The installer and
uninstaller run inside Kaiman. The Linux and Windows x86_64 desktop packages
include `installer` and `uninstaller` launchers (`.exe` on Windows) that delegate to the
sibling executable. The Windows desktop package also contains the WebView2
loader. Targets without a graphical installer do not ship launchers.
The standalone C libraries and KCLib archives are not shipped in these packages.
For example, `make dist linux/x86_64` creates
`dist/kaiman-linux-x86_64.zip`.

The ZIP entries are stored without compression so the desktop updater can
extract distributions without an additional runtime dependency.

The `dist/` directory is excluded from version control. Creating an archive
does not compile, publish or upload a release.
