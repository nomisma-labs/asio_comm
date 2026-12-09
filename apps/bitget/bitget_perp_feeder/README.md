# Bitget USDT perpetual feeder

`bitget_perp_feeder` connects to `wss://ws.bitget.com/v3/ws/public`.

The V3 public socket selects the USDT futures product line with `instType=usdt-futures`. One request
carries all selected topics. A text ping runs every 20 seconds.
[Market data API](https://www.bitget.com/docs/uta/websocket/public/Tickers-Channel)

| Option | Wire channel |
| --- | --- |
| `ticker` | ticker |
| `trade` | publicTrade |
| `depth` | books |

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target bitget_perp_feeder
./build/dev/bin/bitget_perp_feeder --symbols BTCUSDT --channels ticker,trade,depth --exit-after-sec 5
```

The default symbol is `BTCUSDT`. Use the [symbol provider](../bitget_perp_symbol_provider/README.md)
for the catalog. Each run reports message and payload-byte counts on stderr.
Use `--help` for command-line options and the [application guide](../../README.md) for shutdown behavior.
