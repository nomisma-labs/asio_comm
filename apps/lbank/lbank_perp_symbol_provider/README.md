# LBank linear perpetual symbol provider

`lbank_perp_symbol_provider` connects to `https://openapi.lbank.com/api/v3/market/symbols`.

The provider posts `{"category":"linear"}` to the public V3 instruments endpoint with a nanosecond Unix
timestamp in `ex-timestamp`. It emits the linear contracts in `data.list`. The request is public.
[Instruments API][instruments-api]

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target lbank_perp_symbol_provider
./build/dev/bin/lbank_perp_symbol_provider --exit-after-sec 20
```

The default response body limit is 16 MiB. Override it with `--max-response-size BYTES`. The provider
reports the published catalog size on stderr and exits successfully once it writes the catalog.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[instruments-api]: https://www.lbank.info/apidocs/api-reference/market-data/get-instruments/
[apps]: ../../README.md
