# Gate USDT perpetual feeder

`gate_perp_feeder` connects to `wss://fx-ws.gateio.ws/v4/ws/usdt`.

The USDT settlement path scopes the connection to these contracts. Depth subscriptions request the
20-level incremental book at 100 ms, one contract per request.
[Market data API][market-data-api]

| Option | Wire channel |
| --- | --- |
| `ticker` | futures.book_ticker |
| `trade` | futures.trades |
| `depth` | futures.order_book_update |

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target gate_perp_feeder
./build/dev/bin/gate_perp_feeder --symbols BTC_USDT --channels ticker,trade,depth --exit-after-sec 5
```

The default symbol is `BTC_USDT`. Use the [symbol provider][gate-perp-provider] for
the catalog. Each run reports message and payload-byte counts on stderr.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[market-data-api]: https://www.gate.com/docs/developers/futures/ws/
[gate-perp-provider]: ../gate_perp_symbol_provider/README.md
[apps]: ../../README.md
