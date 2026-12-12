# XT USDT perpetual symbol provider

`xt_perp_symbol_provider` connects to `https://fapi.xt.com/future/market/v3/public/symbol/list`.

The USD-margined futures endpoint returns multiple contract types. The provider selects
`contractType=PERPETUAL` in `result.symbols` and retains contract sizes, limits, and precision.
[Instruments API][instruments-api]

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target xt_perp_symbol_provider
./build/dev/bin/xt_perp_symbol_provider --exit-after-sec 20
```

The default response body limit is 16 MiB. Override it with `--max-response-size BYTES`. The provider
reports the published catalog size on stderr and exits successfully once it writes the catalog.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[instruments-api]: https://doc.xt.com/docs/futures/MarketData/get-configuration-information-for-listed-and-tradeable-symbols
[apps]: ../../README.md
