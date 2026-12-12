# LBank linear perpetual feeder

`lbank_perp_feeder` connects to `wss://openapi.lbank.com/wss/openapi/public`.

V3 subscriptions use the public `linear` channel and the pair’s uppercase identifier. Each request
carries a millisecond timestamp. The feeder sends an application ping every 15 seconds.
[Market data API][market-data-api]

| Option | Wire channel |
| --- | --- |
| `ticker` | tick |
| `trade` | trade |
| `depth` | depth (25 levels) |

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target lbank_perp_feeder
./build/dev/bin/lbank_perp_feeder --symbols BTCUSDT --channels ticker,trade,depth --exit-after-sec 5
```

The default symbol is `BTCUSDT`. Use the [symbol provider][lbank-perp-provider] for
the catalog. Each run reports message and payload-byte counts on stderr.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[market-data-api]: https://www.lbank.info/apidocs/websocket/subscription/
[lbank-perp-provider]: ../lbank_perp_symbol_provider/README.md
[apps]: ../../README.md
