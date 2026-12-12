# Documentation

- [kit/][kit]: the docs every Nomisma repo shares: build, conventions, recipes, new repos
  and syncing, and the agent rules.
- [WebSocket][websocket]: state machine, events, usage constraints and validation coverage.
- [HTTPS][https]: request queuing, TLS, deadlines and lifecycle.
- [Timer][timer]: scheduling, generation-safe cancellation and callback lifetime.
- [WebSocket Ping and heartbeats][websocket-ping]: control-Ping design, probe state
  machine and exchange heartbeat policies.
- Find all market-data feeders and symbol providers in the [exchange coverage tables][exchange-coverage].
- [Binance Spot feeder][binance-spot-feeder]: market-data subscriptions and logging.
- [Binance Spot resubscription test][binance-spot-resubscribe-test]: receive-callback
  sends and additional-symbol subscriptions on one connection.
- [Binance Spot symbol provider][binance-spot-provider]: one-shot exchange
  information over WebSocket, including large snapshots.
- [Binance perpetual futures feeder][binance-perp-feeder]: USDⓈ-M subscriptions and logging.
- [Bitflyer Spot feeder][bitflyer-spot-feeder]: public ticker, executions and board data.
- [Deribit perpetual futures feeder][deribit-perp-feeder]: public ticker, trades and order books.
- [OKX Spot feeder][okx-spot-feeder]: public subscriptions and text heartbeats.
- [OKX perpetual swap feeder][okx-perp-feeder] for swap tickers, trades and books.
- [WebSocket example][web-socket-example]: run the client example and configure
  its parameters.
- [Logging and relay example][asio-comm-example]: direct C++ settings, logging
  and an Assembly relay workflow.

[kit]: kit/README.md
[websocket]: asio_comm/web_socket.md
[https]: asio_comm/https.md
[timer]: asio_comm/timer.md
[websocket-ping]: asio_comm/web_socket_ping.md
[exchange-coverage]: ../apps/README.md#exchange-coverage
[binance-spot-feeder]: ../apps/binance/binance_spot_feeder/README.md
[binance-spot-resubscribe-test]: ../apps/binance/binance_spot_resubscribe_test/README.md
[binance-spot-provider]: ../apps/binance/binance_spot_symbol_provider/README.md
[binance-perp-feeder]: ../apps/binance/binance_perp_feeder/README.md
[bitflyer-spot-feeder]: ../apps/bitflyer/bitflyer_spot_feeder/README.md
[deribit-perp-feeder]: ../apps/deribit/deribit_perp_feeder/README.md
[okx-spot-feeder]: ../apps/okx/okx_spot_feeder/README.md
[okx-perp-feeder]: ../apps/okx/okx_perp_feeder/README.md
[web-socket-example]: ../apps/web_socket_example/README.md
[asio-comm-example]: ../apps/asio_comm_example/README.md
