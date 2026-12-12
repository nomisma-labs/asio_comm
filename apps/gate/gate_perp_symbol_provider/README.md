# Gate USDT perpetual symbol provider

`gate_perp_symbol_provider` connects to `https://api.gateio.ws/api/v4/futures/usdt/contracts`.

The futures contract endpoint returns an array of USDT-settled perpetuals. The provider emits the
contract records with the exchange’s tick sizes, contract multiplier, and funding parameters.
[Instruments API][instruments-api]

## Build and run

```sh
cmake --preset dev
cmake --build --preset dev --target gate_perp_symbol_provider
./build/dev/bin/gate_perp_symbol_provider --exit-after-sec 20
```

The default response body limit is 16 MiB. Override it with `--max-response-size BYTES`. The provider
reports the published catalog size on stderr and exits successfully once it writes the catalog.
Use `--help` for command-line options and the [application guide][apps] for shutdown behavior.

[instruments-api]: https://www.gate.com/docs/developers/apiv4/en/#list-all-futures-contracts
[apps]: ../../README.md
