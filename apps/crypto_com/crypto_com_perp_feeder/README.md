# Crypto.com perpetual swap feeder

`crypto_com_perp_feeder` connects to `wss://stream.crypto.com/exchange/v1/market`.

The exchange uses the same public socket for spot and derivatives. Swap identifiers end in `-PERP`. The
feeder waits one second after connection before subscribing and replies to application heartbeats.
[Market data API][market-data-api]

| Option | Wire channel |
| --- | --- |
| `ticker` | ticker |
| `trade` | trade |
| `depth` | book (10 levels) |

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target crypto_com_perp_feeder
./build/dev/bin/crypto_com_perp_feeder --symbols BTCUSD-PERP --channels ticker,trade,depth --exit-after-sec 5
```

The default symbol is `BTCUSD-PERP`. Use the
[symbol provider][crypto-com-perp-provider] for the catalog. Each run reports
message and payload-byte counts on stderr.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[market-data-api]: https://exchange-developer.crypto.com/exchange/v1/docs/api/websocket-single-page/
[crypto-com-perp-provider]: ../crypto_com_perp_symbol_provider/README.md
[apps]: ../../README.md
