# Changelog

## Version 0.4.0

Install and remove Kaiman from a terminal or from the desktop.

- Use `kaiman install [DIRECTORY]` and `kaiman uninstall [DIRECTORY]` for
  scripted deployment. Report the destination or removal result in the CLI.
- Track terminal installations without placing extra files beside the binary,
  and leave unregistered or replaced executables alone.
- Remove a registered desktop installation from the CLI without purging its
  settings. The graphical uninstaller also recognizes the default terminal
  installation and displays a neutral notice when nothing is installed.
- Open desktop dialogs with `kaiman gui install` and `kaiman gui uninstall`.
  Linux includes `installer` and `uninstaller`; Windows includes the
  corresponding `.exe` launchers.

## Version 0.3.0

Kaiman now combines the command line, desktop manager, installer, and
uninstaller in one executable.

- Link the KCLib dependencies into Kaiman and embed the desktop assets.
- Use `kaiman gui`, `kaiman install`, and `kaiman uninstall`. The desktop
  package no longer includes separate installer or uninstaller executables.
- Use `kaiman install` from the new package to update installations whose old
  updater still expects a separate installer. The new updater stages and runs
  Kaiman itself and preserves configuration and the desktop menu entry.
- Keep shared SDK artifacts separate from the application archives, and
  include the iOS and iOS Simulator app bundles in `make dist all`.

## Version 0.2.1

This release adds a Valgrind test target for the native build.

- Add `make test valgrind` to run the native test suite under Valgrind
  with configurable `VALGRIND` and `VALGRIND_FLAGS`.
- Capture Valgrind output in `.build/test/valgrind.log` and report it only
  when the Valgrind run fails, keeping successful test output clean.
- Document the Valgrind test command and runtime dependency in the build
  guide.

## Version 0.2.0

This release introduces manifest-driven dependency resolution using exact
Git revisions, replacing branch-based dependency acquisition.

- Declare each dependency's repository URL, exact tag or commit, and
  project-relative checkout path in `manifest.json`.
- Synchronize dependencies with `make deps`, automatically invoked by
  builds. Explicit synchronization reports each dependency's status.
- Preserve independent Git checkouts, reject local changes and mismatched
  repositories, and reuse locally available revisions without fetching.
- Resolve dependency paths from the manifest in Make and CMake while
  retaining target-specific build and linking behavior.
- Require host CMake 3.19 or later for native JSON parsing.

## Version 0.1.2

This release makes dependency acquisition reproducible without versioning kclib
sources: each required library is fetched from its own GitLab `master` branch,
staged outside the install directory, and installed with fresh Git metadata.

- Fetch missing kclib sources on demand from their GitLab `master` branches.
- Install staged source copies into the project-local dependency directories,
  preserving existing generated state and the dependency Git repository.
- Install each dependency from a fresh `master` clone with its Git metadata.

## Version 0.1.1

This release makes gateway configuration explicit and inspectable: new services
start without a credential scheme, saved settings are changed with `key=value`,
and both `conf` and `list` report the effective values the gateway will apply
rather than raw empty fields.

- `kaiman add` persists `scheme=none` unless a credential scheme is supplied.
- `kaiman set address=...` and `set port=...` change the saved gateway address
  using `key=value`; a host without a port keeps the saved port. `kaiman conf`
  lists public values and `kaiman start` remains the command that listens.
- `kaiman list` prints effective values for unset fields instead of blanks:
  adapter default URL, `auto`/`local` for local adapters, and `none` for unused
  credential sources. `kc_kaiman_service_effective()` exposes that resolution.
- Documentation and CLI regression coverage reflect these changes.
