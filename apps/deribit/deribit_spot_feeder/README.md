# Deribit spot feeder

`deribit_spot_feeder` connects to `wss://www.deribit.com/ws/api/v2`.

The public JSON-RPC feed uses the 100 ms channels. The default is a native Deribit pair.
Coinbase-routed pairs such as `BTC_USDC` offer ticker and book data here. Their public trade tape is on
Coinbase Exchange. The feeder checks every channel in the subscription acknowledgement.
[Market data API][market-data-api]

| Option | Wire channel |
| --- | --- |
| `ticker` | ticker |
| `trade` | trades |
| `depth` | book |

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target deribit_spot_feeder
./build/dev/bin/deribit_spot_feeder --symbols BTC_USDT --channels ticker,trade,depth --exit-after-sec 5
```

The default symbol is `BTC_USDT`. Use the [symbol provider][deribit-spot-provider]
for the catalog. Each run reports message and payload-byte counts on stderr.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[market-data-api]: https://support.deribit.com/hc/en-us/articles/38375233938205-18-August-2026
[deribit-spot-provider]: ../deribit_spot_symbol_provider/README.md
[apps]: ../../README.md
