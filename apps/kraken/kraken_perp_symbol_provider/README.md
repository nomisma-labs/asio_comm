# Kraken perpetual futures symbol provider

`kraken_perp_symbol_provider` connects to `wss://uws.kraken.com/v2/public`.

The Unified WebSocket instrument snapshot includes dated futures and options. The provider keeps `PF_`
linear and `PI_` inverse perpetuals in `data.pairs` and retains the snapshot’s asset metadata.
[Instruments API][instruments-api]

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target kraken_perp_symbol_provider
./build/dev/bin/kraken_perp_symbol_provider --exit-after-sec 20
```

The default WebSocket message limit is 64 MiB. Override it with `--max-message-size BYTES`. The
provider reports the published catalog size on stderr and exits successfully once it writes the
catalog.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[instruments-api]: https://docs.kraken.com/exchange/api-reference/unified-ws/instrument
[apps]: ../../README.md
