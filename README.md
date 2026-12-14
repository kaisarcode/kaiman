# kaiman

kaiman is a unified AI gateway that brings local and cloud AI services
together in one place. Manage your connections, access models from different
providers and continue conversations through a single OpenAI-compatible
gateway.

![kaiman desktop interface](screenshot.png)

## Quick start

- **Library:** Link `libkaiman` to embed the gateway and service configuration in a C application.
- **CLI:** Install or remove a per-user copy with `kaiman install` or
    `kaiman uninstall`. Use `kaiman add`, `kaiman start`, and `kaiman status`
    from a script or terminal.
- **Desktop:** Run `kaiman gui` to configure services and control the gateway
    in a standalone window.

On Linux and Windows desktop builds, use `kaiman gui install` to add a menu
entry and `kaiman gui uninstall` to remove it. The package also provides
`installer` and `uninstaller` launchers (`.exe` on Windows).

## Documentation

- [Providers](doc/providers.md) - supported AI services
- [Configuration](doc/configuration.md) - settings and credentials
- [Sessions](doc/sessions.md) - persistent conversations
- [CLI](doc/cli.md) - command-line and desktop usage
- [HTTP API](doc/http-api.md) - application integration
- [Public API](doc/api.md) - library integration
- [Build](doc/build.md) - building from source

## Dependencies

Git dependencies are declared in `manifest.json` with a repository URL,
an exact Git tag or full commit ID, and a project-relative checkout path.
`make deps` synchronizes the declared revisions; ordinary builds do this
automatically before compiling dependencies for the selected target.

The resolver requires Git and host CMake 3.19 or later for JSON parsing.
It preserves independent Git repositories and does not fetch when the
requested revision is already available locally. A different revision
is selected with a detached checkout. Existing local changes, a different
origin, invalid paths and non-Git directories cause an error without
overwriting existing files.

To change a dependency version, edit its `ref` in the manifest and run
`make` or `make deps`. There is no automatic update to newer releases.
Move any old dependency source directory without Git metadata out of
the declared path before installing; the resolver never deletes it.

## License

[![LGPLv3](https://www.gnu.org/graphics/lgplv3-147x51.png)][lgpl]

This project is distributed under the **GNU Lesser General Public License version 3 (LGPLv3)**.

[lgpl]: https://www.gnu.org/licenses/lgpl-3.0.html
