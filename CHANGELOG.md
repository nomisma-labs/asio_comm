# Changelog

Notable changes to this repo. The format follows [Keep a Changelog][format],
and versions follow [Semantic Versioning][semver]; how to release:
[docs/kit/build.md][versioning].

## [Unreleased]

## [0.14.1] - 2026-12-29

- Use the native timeout utility and a monotonic clock for connection checks on macOS.
- Exercise connection refusal and WebSocket send deadlines with macOS loopback sockets.
- Subscribe to Crypto.com depth updates in the spot feeder.
- Use `nom_core` v0.9.1 for macOS builds with Clang 22.

## [0.14.0] - 2026-12-24

- Replace the public `ctx.io` member with `ctx.get_io()`, which returns the same I/O context by reference.

## [0.13.0] - 2026-12-24

- Expose the event timestamp through `asio_service` with `update_time()` and `current_time()`.

## [0.12.2] - 2026-12-22

- Use `nom_core` v0.9.0 with `json_config` v0.11.0 in source and installed builds.

## [0.12.1] - 2026-12-20

- Use `nom_core` v0.8.0 with `json_config` v0.10.0 in source and installed builds.

## [0.12.0] - 2026-12-16

- Set timer callbacks with `set_callback()` and pass only the deadline or delay to
  `arm_at()` or `arm_after()`. Callbacks persist across expiry, cancellation and rearming.
  Replacing a callback preserves the current deadline.
- Create named timers through `asio_service` with `ctx.create_timer(name)`. Use
  `name()` or `operator<<` to identify a timer.

## [0.11.4] - 2026-12-13

- Move Markdown link definitions to the end of each document and sync the shared kit from
  `cmake_template` v0.14.3.
- Pin `nom_core` v0.7.5.

## [0.11.3] - 2026-12-10

- Add feeders and symbol providers for 13 markets, bringing coverage to all 32 supported spot and
  perpetual markets across 17 venues. Rename `okex_spot_feeder` to `okx_spot_feeder`.
- Add opt-in WebSocket per-message compression for the XT perpetual feeder through `ws_params::permessage_deflate`.
- Make `conn_test.sh --build` verify every registered feeder and symbol provider. The connectivity
  report lists catalog sizes, received market-data messages and observed channels for every market.

## [0.11.2] - 2026-12-09

- Use `nom_core` v0.7.4 with the consolidated base headers.

## [0.11.1] - 2026-12-09

- Use `nom_core` v0.7.3 with `base` v0.10.0.

## [0.11.0] - 2026-12-08

- Export `nom::asio_service` from `nom.asio_comm` so assemblies can share a `boost::asio::io_context` through `ctx().io`.

## [0.10.3] - 2026-12-03

- Pin `nom_core` v0.7.2 and require that patch or a compatible later release for installed consumers.

## [0.10.2] - 2026-12-03

- Pin `nom_core` v0.7.1. Unexpected timer errors log one `ALWAYS` record through `main_logger` before termination.

## [0.10.1] - 2026-12-03

- Use `LFATAL` from `nom_core` v0.7.0 to report unexpected timer completion errors and terminate.

## [0.10.0] - 2026-12-02

- Use `nom::clock::time_point` directly for network event and HTTP response timestamps. Consumers using `nom::network_timestamp` should use `nom::clock::time_point`.

## [0.9.0] - 2026-12-02

- Use the platform system clock from `nom_core` v0.6.0 for network event timestamps, timer deadlines and exchange request timestamps.

## [0.8.0] - 2026-12-02

- Pin `nom_core` v0.5.0 with the `log.file.path` configuration field.

## [0.7.1] - 2026-12-02

- Pin `nom_core` v0.4.1 for the `json_config` path mapping.

## [0.7.0] - 2026-12-02

- Adopt `nom_core` v0.4.0 and require its 0.4 package for installed consumers.

## [0.6.2] - 2026-11-24

- Support CMake 4.5 native `import std` and retain CMake 4.4 support through cmake_template v0.14.1.
- Update dependency pins to nom_core v0.3.2.

## [0.6.1] - 2026-11-12

### Changed

- Pin `nom_core v0.3.1`, including the clean-history `base v0.6.0` release and the
  updated configuration and logging dependencies. Public APIs and runtime behavior are unchanged.

## [0.6.0] - 2026-11-12

### Changed

- Pin `nom_core v0.3.0` and use its aggregate `nom.core` module throughout the library,
  examples and tests, replacing separate core module imports and component target links.
- Publicly link `nom::core` and require the `nom_core 0.3` installed package, keeping core
  dependency selection and logging JSON mappings in the core integration repository.

## [0.5.0] - 2026-11-11

### Changed

- License project-owned code and documentation under Sustainable Use License 1.0 (source available), retaining
  Alexey Tkachenko's copyright. Third-party dependencies retain their own licenses.
- Synchronize cmake_template v0.14.0 and record the repository license policy;
  the shared kit retains MIT independently of the project selection.
- Include the project license in installed artifacts alongside the applicable
  toolchain and dependency notices.
- Update internal dependency pins to `nom_core v0.2.0`.
- Align installed-package requirements with base 0.5, assembly 0.6 and spd_logger 0.9.

## [0.4.0] - 2026-11-11

### Changed

- Use `nom_core` as the sole direct repository dependency. It selects `base`, `assembly`,
  `spd_logger` and `json_config` together, making their targets available to source consumers.
- Keep explicit component target links and installed-package dependencies; the communication
  API is unchanged.

### Upgrade

- Run `git submodule update --init --recursive` to populate `external/nom_core` and its
  dependencies. Recreate build directories so cached dependency paths use the new layout.
- Consumers can obtain communication and core components through one `asio_comm` submodule.
  Continue linking the component targets used by each library or application.

## [0.3.1] - 2026-11-08

### Changed

- Pin `spd_logger v0.8.0` for no-throw `LERROR` and `LALWAYS` calls and update the
  installed-package dependency requirement.

## [0.3.0] - 2026-11-08

### Changed

- Move library sources from `core/` to `src/` and synchronize the shared build kit with
  `cmake_template v0.13.0`. Module names, CMake targets and installed paths remain unchanged.
- Pin `base v0.4.0`, `assembly v0.5.0` and `spd_logger v0.7.0`, including the nested
  `base` dependency, and update installed-package dependency requirements.

### Fixed

- Construct the shared application signal handler from the I/O executor, avoiding GCC 16's
  false uninitialized-context warning in optimized feeder and provider builds.

### Upgrade

- Recreate existing build directories and compilation databases after updating submodules.
- Source consumers must use the migrated dependencies with the `cmake_template v0.13.0`
  helpers (or newer compatible helpers); installed-package consumers must provide the
  dependency versions listed above.

## [0.2.0] - 2026-11-05

### Added

- `nom::https`: asynchronous HTTP/1.1 over verified TLS, validated requests and parameters,
  bounded request queuing, connection/request/shutdown deadlines, move support and an example app.
- `nom::timer`: one-shot scheduling with generation-safe cancellation/rearming, move support,
  fatal diagnostics for unexpected backend errors and an example app.
- Optional active/passive WebSocket control-Ping policies with deadline enforcement, plus one
  connection deadline covering DNS, TCP, TLS and WebSocket upgrade.
- Twenty public market-data feeders and nineteen WebSocket/HTTPS symbol providers, with per-app
  API documentation; binary feeds log message type and size without decoding market payloads.
- Shared application termination through Assembly/relay: Ctrl-C/SIGTERM and optional
  `--exit-after-sec` limits for every feeder and provider.
- `tools/asio_comm/conn_test.sh`: sequential live checks, optional group builds, process deadlines,
  payload statistics and Markdown reports. The saved connectivity report records the current coverage.
- Local TLS and fault-injection coverage for lifecycle, deadlines, large messages, moves,
  cancellation, exchange protocols and application termination; offline connectivity-runner tests.

### Changed

- WebSocket session lifetime, initial/terminal states and move operations; delegates and
  connection-only storage now live with the session, with consistent failure cleanup.
- WebSocket parameters now use validation and `update_params()` instead of mutable parameter
  access. Public exports are narrowed; applications include their own Boost executor/context types.
- HTTPS, WebSocket and application timers use `nom::timer` to suppress canceled/superseded callbacks.
- Exchange examples are grouped by exchange under `apps/`, with `feeders` and `providers` build
  targets. They remain explicitly buildable in `dev` while excluded from its default build.

### Removed

- The WebSocket receive-data watchdog. Subscribers own useful-data freshness checks because
  application heartbeats and acknowledgements also arrive as data frames.

## [0.1.0] - 2026-10-29

### Added

- Initial TLS WebSocket client (`nom::web_socket`) built on Boost.Asio and Boost.Beast.

[format]: https://keepachangelog.com/en/1.1.0/
[semver]: https://semver.org
[versioning]: docs/kit/build.md#versioning
