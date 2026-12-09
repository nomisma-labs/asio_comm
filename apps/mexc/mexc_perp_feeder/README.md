# MEXC perpetual futures feeder

`mexc_perp_feeder` connects to `wss://contract.mexc.com/edge`.

The contract socket publishes JSON. The feeder requests uncompressed payloads and a five-level book
snapshot. It sends an application ping every 15 seconds.
[Market data API](https://mexcdevelop.github.io/apidocs/contract_v1_en/)

| Option | Wire channel |
| --- | --- |
| `ticker` | sub.ticker |
| `trade` | sub.deal |
| `depth` | sub.depth.full (5 levels) |

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target mexc_perp_feeder
./build/dev/bin/mexc_perp_feeder --symbols BTC_USDT --channels ticker,trade,depth --exit-after-sec 5
```

The default symbol is `BTC_USDT`. Use the [symbol provider](../mexc_perp_symbol_provider/README.md) for
the catalog. Each run reports message and payload-byte counts on stderr.
Use `--help` for command-line options and the [application guide](../../README.md) for shutdown behavior.
