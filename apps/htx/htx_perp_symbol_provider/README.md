# HTX linear perpetual swap symbol provider

`htx_perp_symbol_provider` connects to `https://api.hbdm.com/linear-swap-api/v1/swap_contract_info`.

The linear swap contract information endpoint returns contract codes, contract sizes, and price ticks.
The provider keeps `business_type=swap`.
[Instruments API][instruments-api]

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target htx_perp_symbol_provider
./build/dev/bin/htx_perp_symbol_provider --exit-after-sec 20
```

The default response body limit is 16 MiB. Override it with `--max-response-size BYTES`. The provider
reports the published catalog size on stderr and exits successfully once it writes the catalog.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[instruments-api]: https://huobiapi.github.io/docs/usdt_swap/v1/en/
[apps]: ../../README.md
