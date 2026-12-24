# asio_comm

<!-- repo-description:begin -->
`asio_comm` provides C++ TLS WebSocket and asynchronous HTTPS/HTTP/1.1 clients, plus a
generation-safe timer, for connectivity to cryptocurrency exchanges. The repository includes
public market-data feeders, WebSocket and HTTPS symbol providers, communication/timer/logging
examples, and a live connectivity test runner.
<!-- repo-description:end -->

## Components

- [WebSocket][websocket]: TLS client, state machine, events and usage constraints.
- [HTTPS][https]: asynchronous HTTP/1.1 requests, bounded queuing and deadlines.
- [Timer][timer]: one-shot scheduling with generation-safe cancellation.

The `asio_service` node owns the assembly's I/O context. Access it through
`ctx.get_io()` and create timers on it with `ctx.create_timer(name)`.
Event sources call `ctx.update_time(ts)` before dispatch. Consumers read that
timestamp through `ctx.current_time()` until the next update.

Library sources are in `src/asio_comm/`. The library target is `nom::asio_comm`;
its C++ module is `nom.asio_comm`.

## Example applications

See the [application overview][apps] for market-data feeders, symbol providers,
exchange hosting information, and links to each example's build and usage instructions.

## Build

Install the tools listed in the [build guide][toolchain], then run from the repository root:

```bash
git submodule update --init --recursive
cmake --workflow --preset dev
```

`./bootstrap.sh` performs fresh builds, tests and quality checks for every preset except `release`.
See the [build guide][build] for toolchain requirements, presets and everyday commands.

## Dependencies

The sole direct Git submodule is `external/nom_core`, loaded through `FetchContent`.
It pins `base`, `assembly`, `spd_logger`, and `json_config` together. Initialize submodules
recursively to fetch the complete set. Library code, examples and tests use the `nom.core`
module and `nom::core` target for common types, URL utilities, composition, logging and
JSON configuration. Include macro headers directly from their owning libraries.

`nom::asio_comm` publicly links `nom::core`. Its installed package requires `nom_core 0.9.0` or a compatible patch release.
Core modules and their logging configuration JSON mappings are available to consumers
through the same dependency bundle. See the [core usage guide][nom-core].

The communication clients also use Boost.Asio/Beast and OpenSSL. Install the OpenSSL development
package and a system CA certificate bundle; the loopback integration test also uses the
`openssl` command-line tool and Python's standard library. The HTX feeders additionally need the
zlib development package to handle compressed application heartbeats.

| Repository | Pin |
|---|---|
| `nom_core` | `v0.9.0` |

See [nom_core's dependency list][dependencies] for its component pins.

## Documentation

- [Documentation index][docs]
- [Development recipes][guide]
- [Changelog][changelog]
- [TODO and work plans][todo]
- [Agent instructions][agents]

## License

Project-owned code and documentation use the [Sustainable Use License 1.0][license]
and are source available. Copyright belongs to Alexey Tkachenko. The synchronized
build kit and any MIT exceptions listed in `project_license.json` retain their
[MIT notice][mit]; dependencies retain their own licenses.

[websocket]: docs/asio_comm/web_socket.md
[https]: docs/asio_comm/https.md
[timer]: docs/asio_comm/timer.md
[apps]: apps/README.md
[toolchain]: docs/kit/build.md#toolchain
[build]: docs/kit/build.md
[nom-core]: external/nom_core/docs/nom_core/README.md
[dependencies]: external/nom_core/README.md#dependencies
[docs]: docs/README.md
[guide]: docs/kit/howto.md
[changelog]: CHANGELOG.md
[todo]: TODO.md
[agents]: AGENTS.md
[license]: LICENSE
[mit]: cmake/kit/LICENSE
