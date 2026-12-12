# MEXC perpetual futures symbol provider

`mexc_perp_symbol_provider` connects to `https://api.mexc.com/api/v1/contract/detail`.

The public contract table contains contract sizes, settlement currencies, and price and volume units.
The provider selects `futureType=1`.
[Instruments API][instruments-api]

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target mexc_perp_symbol_provider
./build/dev/bin/mexc_perp_symbol_provider --exit-after-sec 20
```

The default response body limit is 16 MiB. Override it with `--max-response-size BYTES`. The provider
reports the published catalog size on stderr and exits successfully once it writes the catalog.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[instruments-api]: https://mexcdevelop.github.io/apidocs/contract_v1_en/
[apps]: ../../README.md
