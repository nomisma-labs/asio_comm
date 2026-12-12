# XT USDT perpetual feeder

`xt_perp_feeder` connects to `wss://fstream.xt.com/ws/market`.

The futures socket accepts lowercase symbols and an uppercase `SUBSCRIBE` method. The feeder offers
`permessage-deflate` during the upgrade. Beast decompresses messages before logging. Incremental depth
messages carry update IDs.
[Market data API][market-data-api]

| Option | Wire channel |
| --- | --- |
| `ticker` | agg_ticker |
| `trade` | trade |
| `depth` | depth_update (100 ms) |

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target xt_perp_feeder
./build/dev/bin/xt_perp_feeder --symbols btc_usdt --channels ticker,trade,depth --exit-after-sec 5
```

The default symbol is `btc_usdt`. Use the [symbol provider][xt-perp-provider] for
the catalog. Each run reports message and payload-byte counts on stderr.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[market-data-api]: https://doc.xt.com/docs/futures/WebsocKetV2/OrderbookManage
[xt-perp-provider]: ../xt_perp_symbol_provider/README.md
[apps]: ../../README.md
