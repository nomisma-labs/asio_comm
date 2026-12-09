# Coinbase Global Derivatives perpetual feeder

`coinbase_perp_feeder` connects to `wss://streams.drb.coinbase.com/ws/api/v2`.

Coinbase Global Derivatives publishes JSON-RPC ticker, trades, and book notifications at the public 100
ms interval. The feeder checks that the subscription acknowledgement includes every requested channel.
[Market data API](https://docs.cdp.coinbase.com/coinbase-app/advanced-trade-apis/websocket/websocket-endpoints)

| Option | Wire channel |
| --- | --- |
| `ticker` | ticker |
| `trade` | trades |
| `depth` | book |

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target coinbase_perp_feeder
./build/dev/bin/coinbase_perp_feeder --symbols BTC_USDC-PERPETUAL --channels ticker,trade,depth --exit-after-sec 5
```

The default symbol is `BTC_USDC-PERPETUAL`. Use the
[symbol provider](../coinbase_perp_symbol_provider/README.md) for the catalog. Each run reports message
and payload-byte counts on stderr.
Use `--help` for command-line options and the [application guide](../../README.md) for shutdown behavior.
