# Documentation

- [kit/](kit/README.md): the docs every Nomisma repo shares: build, conventions, recipes, new repos
  and syncing, and the agent rules.
- [WebSocket](asio_comm/web_socket.md): state machine, events, usage constraints and validation coverage.
- [HTTPS](asio_comm/https.md): request queuing, TLS, deadlines and lifecycle.
- [Timer](asio_comm/timer.md): scheduling, generation-safe cancellation and callback lifetime.
- [WebSocket Ping and heartbeats](asio_comm/web_socket_ping.md): control-Ping design, probe state
  machine and exchange heartbeat policies.
- Find all market-data feeders and symbol providers in the [exchange coverage tables](../apps/README.md#exchange-coverage).
- [Binance Spot feeder](../apps/binance/binance_spot_feeder/README.md): market-data subscriptions and logging.
- [Binance Spot resubscription test](../apps/binance/binance_spot_resubscribe_test/README.md): receive-callback
  sends and additional-symbol subscriptions on one connection.
- [Binance Spot symbol provider](../apps/binance/binance_spot_symbol_provider/README.md): one-shot exchange
  information over WebSocket, including large snapshots.
- [Binance perpetual futures feeder](../apps/binance/binance_perp_feeder/README.md): USDⓈ-M subscriptions and logging.
- [Bitflyer Spot feeder](../apps/bitflyer/bitflyer_spot_feeder/README.md): public ticker, executions and board data.
- [Deribit perpetual futures feeder](../apps/deribit/deribit_perp_feeder/README.md): public ticker, trades and order books.
- [OKX Spot feeder](../apps/okx/okx_spot_feeder/README.md): public subscriptions and text heartbeats.
- [OKX perpetual swap feeder](../apps/okx/okx_perp_feeder/README.md) for swap tickers, trades and books.
- [WebSocket example](../apps/web_socket_example/README.md): run the client example and configure
  its parameters.
- [Logging and relay example](../apps/asio_comm_example/README.md): direct C++ settings, logging
  and an Assembly relay workflow.
