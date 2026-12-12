# kucoin spot feeder

`kucoin_spot_feeder` uses `nom::web_socket` and Assembly/relay with C++ defaults in [config.h][config].

## Build and run

From the repository root, after installing the [build prerequisites][toolchain]:

```bash
cmake --preset dev
cmake --build --preset dev --target kucoin_spot_feeder
./build/dev/bin/kucoin_spot_feeder
./build/dev/bin/kucoin_spot_feeder --exit-after-sec 10
./build/dev/bin/kucoin_spot_feeder --help
```

Default endpoint: `wss://x-push-spot.kucoin.com`. `--endpoint` overrides it for alternate regions or local TLS peers.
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

Uses the current public V2 `x-push-spot` endpoint, with uppercase `BTC-USDT`; no Classic bullet-token bootstrap is used. Channels select ticker plus `obu` depth 1 for BBO, trade, and `obu` depth 50 snapshots (100 ms). Each uppercase `SUBSCRIBE` is spaced by 200 ms. Application pings run every 15 seconds.

- [Official API reference 1][api-1]
- [Official API reference 2][api-2]
- [Official API reference 3][api-3]
- [Official API reference 4][api-4]

## Assembly integration

The I/O node, terminator and lifecycle events are shared in [common_app_nodes.h][app-nodes].
Exchange nodes and assembly composition remain in [main.cpp][main].

[config.h][config] contains defaults, argument parsing and `app_config::validate()`. Validation returns
`std::expected<void, std::string>` and leaves the configuration unchanged. In [main.cpp][main],
`asio_service` owns the I/O context, `app_terminator` owns signals and an optional exit timer,
`kucoin_spot_client` owns the WebSocket and its protocol callbacks, and `market_data_logger`
consumes responses through `nom::relay<Traits>::pass_response`. `kucoin_spot_assembly` combines these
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
wire requests, fragmented messages, heartbeat handling and shutdown. A short public production subscription was verified on 2026-11-02.

The `asio_comm_feeder_exit` local TLS suite checks zero/positive limits, delayed connection setup,
Ctrl+C/SIGTERM, cancellation during setup, failure exits and invalid runtime arguments.

[Applications overview][apps]

[config]: config.h
[toolchain]: ../../../docs/kit/build.md#toolchain
[api-1]: https://www.kucoin.com/docs-new/3470355w0
[api-2]: https://www.kucoin.com/docs-new/3470359w0
[api-3]: https://www.kucoin.com/docs-new/3470354w0
[api-4]: https://www.kucoin.com/docs-new/websocket-api/introduction
[app-nodes]: ../../common_app_nodes.h
[main]: main.cpp
[apps]: ../../README.md
