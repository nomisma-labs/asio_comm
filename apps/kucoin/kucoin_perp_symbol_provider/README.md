# KuCoin perpetual futures symbol provider

`kucoin_perp_symbol_provider` connects to `https://api-futures.kucoin.com/api/v1/contracts/active`.

The active futures contracts endpoint includes dated and perpetual instruments. The provider selects
the perpetual contract type `FFWCSX`. This includes open perpetuals with a scheduled delisting date.
Symbols and multipliers stay in KuCoin’s native format.
[Instruments API][instruments-api]

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target kucoin_perp_symbol_provider
./build/dev/bin/kucoin_perp_symbol_provider --exit-after-sec 20
```

The default response body limit is 16 MiB. Override it with `--max-response-size BYTES`. The provider
reports the published catalog size on stderr and exits successfully once it writes the catalog.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[instruments-api]: https://www.kucoin.com/docs-new/rest/futures-trading/market-data/get-all-symbols
[apps]: ../../README.md
