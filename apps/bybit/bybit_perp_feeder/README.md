# Bybit linear perpetual feeder

`bybit_perp_feeder` connects to `wss://stream.bybit.com/v5/public/linear`.

The V5 linear feed includes best bid and ask in its ticker. The feeder subscribes to three topic
families in one request and sends an application ping every 20 seconds.
[Market data API][market-data-api]

| Option | Wire channel |
| --- | --- |
| `ticker` | tickers |
| `trade` | publicTrade |
| `depth` | orderbook.50 |

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target bybit_perp_feeder
./build/dev/bin/bybit_perp_feeder --symbols BTCUSDT --channels ticker,trade,depth --exit-after-sec 5
```

The default symbol is `BTCUSDT`. Use the [symbol provider][bybit-perp-provider] for
the catalog. Each run reports message and payload-byte counts on stderr.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[market-data-api]: https://bybit-exchange.github.io/docs/v5/ws/connect
[bybit-perp-provider]: ../bybit_perp_symbol_provider/README.md
[apps]: ../../README.md
