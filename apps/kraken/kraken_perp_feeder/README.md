# Kraken perpetual futures feeder

`kraken_perp_feeder` connects to `wss://uws.kraken.com/v2/public`.

Subscriptions use the Unified WebSocket with `asset_class=derivatives`. The feeder accepts Kraken’s
`PF_` and `PI_` perpetual contract identifiers and requests channel snapshots.
[Market data API][market-data-api]

| Option | Wire channel |
| --- | --- |
| `ticker` | ticker |
| `trade` | trade |
| `depth` | book (100 levels) |

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target kraken_perp_feeder
./build/dev/bin/kraken_perp_feeder --symbols PF_XBTUSD --channels ticker,trade,depth --exit-after-sec 5
```

The default symbol is `PF_XBTUSD`. Use the [symbol provider][kraken-perp-provider]
for the catalog. Each run reports message and payload-byte counts on stderr.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[market-data-api]: https://docs.kraken.com/exchange/api-reference/unified-websocket
[kraken-perp-provider]: ../kraken_perp_symbol_provider/README.md
[apps]: ../../README.md
