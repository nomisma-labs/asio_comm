# HTX linear perpetual swap feeder

`htx_perp_feeder` connects to `wss://api.hbdm.com/linear-swap-ws`.

The feeder uses uppercase contract codes on the linear swap socket. It inflates gzip messages to
identify channels and answer heartbeat pings, then logs the channel and the original compressed payload
size. [Market data API][market-data-api]

| Option | Wire channel |
| --- | --- |
| `ticker` | bbo |
| `trade` | trade.detail |
| `depth` | depth.step0 |

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target htx_perp_feeder
./build/dev/bin/htx_perp_feeder --symbols BTC-USDT --channels ticker,trade,depth --exit-after-sec 5
```

The default symbol is `BTC-USDT`. Use the [symbol provider][htx-perp-provider] for
the catalog. Each run reports message and payload-byte counts on stderr.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[market-data-api]: https://huobiapi.github.io/docs/usdt_swap/v1/en/
[htx-perp-provider]: ../htx_perp_symbol_provider/README.md
[apps]: ../../README.md
