# Bitget USDT perpetual symbol provider

`bitget_perp_symbol_provider` connects to
`https://api.bitget.com/api/v3/market/instruments?category=USDT-FUTURES`.

The USDT futures instrument list is filtered on `type=perpetual`. The output retains the exchange’s
quantity, price, and status fields.
[Instruments API][instruments-api]

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target bitget_perp_symbol_provider
./build/dev/bin/bitget_perp_symbol_provider --exit-after-sec 20
```

The default response body limit is 16 MiB. Override it with `--max-response-size BYTES`. The provider
reports the published catalog size on stderr and exits successfully once it writes the catalog.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[instruments-api]: https://www.bitget.com/legacy-docs/uta/public/Instruments
[apps]: ../../README.md
