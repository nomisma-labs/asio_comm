# binance spot sbe feeder

`binance_spot_sbe_feeder` uses `nom::web_socket` and Assembly/relay with C++ defaults in [config.h][config].

## Build and run

From the repository root, after installing the [build prerequisites][toolchain]:

```bash
cmake --preset dev
cmake --build --preset dev --target binance_spot_sbe_feeder
export BINANCE_SBE_API_KEY=YOUR_ED25519_API_KEY
./build/dev/bin/binance_spot_sbe_feeder
./build/dev/bin/binance_spot_sbe_feeder --exit-after-sec 10
./build/dev/bin/binance_spot_sbe_feeder --help
```

Default endpoint: `wss://stream-sbe.binance.com/ws`. `--endpoint` overrides it for alternate regions or local TLS peers.
`--max-message-size BYTES` sets the incoming-message limit (default 16 MiB).
`--symbols A,B` and `--channels ticker,trade,depth` select the streams; the source comments document limits.

## Runtime and shutdown

`--exit-after-sec SECONDS` accepts unsigned whole seconds; omission means no runtime limit.
Positive values count from the completed WebSocket handshake, independently of data; `0` closes
immediately after connection, before subscriptions or heartbeat scheduling. Connection setup has
its own WebSocket deadline and is excluded from this limit.

Ctrl+C (`SIGINT`) and `SIGTERM` also work during setup. Signals and runtime expiry exit **0**;
connection failures, unexpected disconnection and invalid arguments exit **1**. Stop cancels timers
and signal waits, closes the transport through `web_socket::close()`, drains pending callbacks and
flushes logs. It does not wait for a WebSocket closing handshake. There is no automatic reconnect.

## API decisions

Uses lowercase wire symbols and channels `bestBidAsk`, `trade` and `depth` (20 ms). Subscription commands/acks are JSON; market data is SBE. Logs only the template name/ID and message size. An eight-byte little-endian header is inspected; fields in the market body are not decoded. Unknown/truncated templates are labeled safely.

The API key is sent only in `X-MBX-APIKEY`. No private key, signature or trading permission is needed.

- [Official API reference 1][api-1]
- [Official API reference 2][api-2]

## Assembly integration

The I/O node, terminator and lifecycle events are shared in [common_app_nodes.h][app-nodes].
Exchange nodes and assembly composition remain in [main.cpp][main].

[config.h][config] contains defaults, argument parsing and `app_config::validate()`. Validation returns
`std::expected<void, std::string>` and leaves the configuration unchanged. In [main.cpp][main],
`asio_service` owns the I/O context, `app_terminator` owns signals and an optional exit timer,
`binance_spot_sbe_client` owns the WebSocket and its protocol callbacks, and `market_data_logger`
consumes responses through `nom::relay<Traits>::pass_response`. `binance_spot_sbe_assembly` combines these
nodes; `app` starts them through the relay and runs the single I/O thread. Any required heartbeat
or subscription timer belongs to the client node. Borrowed response views are consumed synchronously.

The client relays `feed_event::connected` and `feed_event::failed` to `app_terminator` through
`pass_response`. The terminator fixes the exit result on the first stop and sends stop through
`pass_request`; it must precede all other stop handlers because this starts after the emitting node.
The client retains responsibility for its WebSocket and any exchange timers. `app` runs the context
until all callbacks drain and returns the result exposed by the terminator's context mixin.

## Workflow and validation

Connect → send subscriptions → log acknowledgements and updates → maintain the documented heartbeat.
The app does not reconnect, reconstruct books or verify sequence continuity. The single I/O thread
also runs synchronous relay/log delivery.

The `asio_comm_exchange_apps` integration suite in the `complete` preset uses local TLS peers to check
wire requests, fragmented messages, heartbeat handling and shutdown. Production SBE access remains unverified without an API key; local tests use a dummy header and SBE fixtures.

The `asio_comm_feeder_exit` local TLS suite checks zero/positive limits, delayed connection setup,
Ctrl+C/SIGTERM, cancellation during setup, failure exits and invalid runtime arguments.

[Applications overview][apps]

[config]: config.h
[toolchain]: ../../../docs/kit/build.md#toolchain
[api-1]: https://github.com/binance/binance-spot-api-docs/blob/master/sbe-market-data-streams.md
[api-2]: https://github.com/binance/binance-spot-api-docs/blob/master/sbe/schemas/stream_1_0.xml
[app-nodes]: ../../common_app_nodes.h
[main]: main.cpp
[apps]: ../../README.md
