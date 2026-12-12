# Crypto.com perpetual swap symbol provider

`crypto_com_perp_symbol_provider` connects to
`https://api.crypto.com/exchange/v1/public/get-instruments`.

The public catalog includes several product types. The provider selects entries whose `inst_type` is
`PERPETUAL_SWAP` and retains their tick sizes, currencies, and contract specifications.
[Instruments API][instruments-api]

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target crypto_com_perp_symbol_provider
./build/dev/bin/crypto_com_perp_symbol_provider --exit-after-sec 20
```

The default response body limit is 16 MiB. Override it with `--max-response-size BYTES`. The provider
reports the published catalog size on stderr and exits successfully once it writes the catalog.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[instruments-api]: https://exchange-docs.crypto.com/exchange/v1/rest-ws/index.html#public-get-instruments
[apps]: ../../README.md
