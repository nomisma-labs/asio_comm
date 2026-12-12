# Bybit linear perpetual symbol provider

`bybit_perp_symbol_provider` connects to
`https://api.bybit.com/v5/market/instruments-info?category=linear&limit=1000`.

The provider follows each `nextPageCursor` and selects `contractType=LinearPerpetual`. It emits one V5
envelope after the last page, with an empty cursor. A repeated cursor, a failed page, or a combined
response larger than `--max-response-size` fails the request before publication.
[Instruments API][instruments-api]

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target bybit_perp_symbol_provider
./build/dev/bin/bybit_perp_symbol_provider --exit-after-sec 20
```

The default response body limit is 16 MiB. Override it with `--max-response-size BYTES`. The provider
reports the published catalog size on stderr and exits successfully once it writes the catalog.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[instruments-api]: https://bybit-exchange.github.io/docs/v5/market/instrument
[apps]: ../../README.md
