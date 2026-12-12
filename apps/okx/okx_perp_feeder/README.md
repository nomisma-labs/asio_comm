# OKX perpetual swap feeder

`okx_perp_feeder` logs raw public WebSocket messages for OKX perpetual swaps. It subscribes
to tickers, trades and order books for `BTC-USDT-SWAP` by default.
[Configuration][config] · [Feeder implementation][main]

## Build and run

From the repository root, run

```bash
cmake --preset dev
cmake --build --preset dev --target okx_perp_feeder
./build/dev/bin/okx_perp_feeder --exit-after-sec 5
./build/dev/bin/okx_perp_feeder --symbols BTC-USDT-SWAP,ETH-USDT-SWAP --channels trade,depth
```

`--symbols` accepts comma-separated swap instrument IDs. Lowercase input is converted to
uppercase on the wire. Both hyphenated IDs such as `BTC-USD-SWAP` and families with an
underscore such as `BTC-USD_UM-SWAP` are supported. Use the public instruments catalog with
`instType=SWAP` to find listed contracts. [OKX instruments][okx-instruments]

| Channel option | OKX channel | Payload |
| --- | --- | --- |
| `ticker` | `tickers` | Last price and best bid and ask |
| `trade` | `trades` | Trades with size expressed in contracts |
| `depth` | `books` | Initial 400-level book followed by changes at 100 ms intervals |

The feeder sends one subscription to `wss://ws.okx.com/ws/v5/public` and a text `ping` every
20 seconds. `--endpoint` overrides the URL. Requests exceeding 64 KiB are rejected before
connecting. The feeder logs acknowledgements, errors and text pongs alongside market data.
[OKX subscriptions][okx-subscriptions] · [OKX books][okx-books]

## Shutdown and statistics

The default run continues until stopped or disconnected. A positive `--exit-after-sec` counts
from the completed WebSocket handshake. A value of `0` closes the connection before subscribing.
Timer expiry, Ctrl+C and SIGTERM exit with status 0. Connection failures and unexpected
disconnects exit with status 1.

After shutdown, `CONN_STATS` on stderr reports the number and total size of relayed application
payloads. This includes subscription acknowledgements and text pongs. The `asio_comm_exchange_feeders`
and `asio_comm_feeder_exit` integration tests exercise the wire messages and shutdown using local
TLS peers.

[config]: config.h
[main]: main.cpp
[okx-instruments]: https://www.okx.com/docs-v5/en/#public-data-rest-api-get-instruments
[okx-subscriptions]: https://www.okx.com/docs-v5/en/#overview-websocket-subscribe
[okx-books]: https://www.okx.com/docs-v5/en/#order-book-trading-market-data-ws-order-book-channel
