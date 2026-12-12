# Deribit spot symbol provider

`deribit_spot_symbol_provider` connects to `wss://www.deribit.com/ws/api/v2`.

The WebSocket request calls `public/get_instruments` with `currency=any`, `kind=spot`, and
`expired=false`. The result includes routing flags on pairs whose liquidity comes from Coinbase
Exchange. [Instruments API][instruments-api]

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target deribit_spot_symbol_provider
./build/dev/bin/deribit_spot_symbol_provider --exit-after-sec 20
```

The default WebSocket message limit is 64 MiB. Override it with `--max-message-size BYTES`. The
provider reports the published catalog size on stderr and exits successfully once it writes the
catalog.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[instruments-api]: https://docs.deribit.com/api-reference/market-data/public-get_instruments
[apps]: ../../README.md
