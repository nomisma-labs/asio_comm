# OKX perpetual swap symbol provider

`okx_perp_symbol_provider` connects to `https://www.okx.com/api/v5/public/instruments?instType=SWAP`.

The request selects `instType=SWAP`. The provider writes the public V5 swap catalog, including contract
values, settlement currencies, price ticks, and lot sizes.
[Instruments API][instruments-api]

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target okx_perp_symbol_provider
./build/dev/bin/okx_perp_symbol_provider --exit-after-sec 20
```

The default response body limit is 16 MiB. Override it with `--max-response-size BYTES`. The provider
reports the published catalog size on stderr and exits successfully once it writes the catalog.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[instruments-api]: https://www.okx.com/docs-v5/en/#public-data-rest-api-get-instruments
[apps]: ../../README.md
