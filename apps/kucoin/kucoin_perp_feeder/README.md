# KuCoin perpetual futures feeder

`kucoin_perp_feeder` connects to `wss://x-push-futures.kucoin.com`.

Each subscription uses the public futures socket and `tradeType=FUTURES`. The ticker option also
requests level-one quotes. The depth option requests the 50-level book. The client pings every 15
seconds. [Market data API][market-data-api]

| Option | Wire channel |
| --- | --- |
| `ticker` | ticker and obu (level 1) |
| `trade` | trade |
| `depth` | obu (50 levels) |

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target kucoin_perp_feeder
./build/dev/bin/kucoin_perp_feeder --symbols XBTUSDTM --channels ticker,trade,depth --exit-after-sec 5
```

The default symbol is `XBTUSDTM`. Use the [symbol provider][kucoin-perp-provider]
for the catalog. Each run reports message and payload-byte counts on stderr.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[market-data-api]: https://www.kucoin.com/docs-new/websocket-api/introduction
[kucoin-perp-provider]: ../kucoin_perp_symbol_provider/README.md
[apps]: ../../README.md
