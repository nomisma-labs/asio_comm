# Coinbase Global Derivatives perpetual symbol provider

`coinbase_perp_symbol_provider` connects to
`https://drb.coinbase.com/api/v2/public/get_instruments?currency=any&kind=future&expired=false`.

The public JSON-RPC futures list includes dated contracts. The provider keeps entries with
`settlement_period=perpetual` across currencies and preserves each contract’s original fields.
[Instruments API][instruments-api] ·
[Coinbase venue migration][coinbase-venue-migration]

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target coinbase_perp_symbol_provider
./build/dev/bin/coinbase_perp_symbol_provider --exit-after-sec 20
```

The default response body limit is 16 MiB. Override it with `--max-response-size BYTES`. The provider
reports the published catalog size on stderr and exits successfully once it writes the catalog.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[instruments-api]: https://docs.deribit.com/api-reference/market-data/public-get_instruments
[coinbase-venue-migration]: https://help.coinbase.com/en/international-exchange/deribit/what-you-need-to-know
[apps]: ../../README.md
