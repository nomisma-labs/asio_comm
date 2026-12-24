# Asio communication documentation

<!-- SPDX-FileCopyrightText: 2026 Alexey Tkachenko -->
<!-- SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0 -->

The [communication module](src/asio_comm/asio_comm.cppm) connects applications to exchanges
over WebSocket and HTTPS. The [asio_service](src/asio_comm/asio_service.cppm) node owns the
I/O context and supplies timers. To work with a particular market, find its
[symbol provider and feeder](apps/README.md#exchange-coverage). The provider retrieves the
instrument catalog and the feeder subscribes to the instruments you select.

## Proposed reading order

| Topic | Question to answer | Starting points |
| --- | --- | --- |
| [Overview](#overview) | Where do the clients and the I/O service fit in an application? | [Project overview](README.md), [Documentation index](docs/README.md) |
| [Client contracts](#client-contracts) | What happens to a pending operation when the connection closes or a timer changes? | [WebSocket](docs/asio_comm/web_socket.md), [Heartbeats](docs/asio_comm/web_socket_ping.md), [HTTPS](docs/asio_comm/https.md), [Timer](docs/asio_comm/timer.md) |
| [Small examples](#small-examples) | How can I exercise a client or timer in a minimal assembly? | [Relay](apps/asio_comm_example/README.md), [WebSocket](apps/web_socket_example/README.md), [HTTPS](apps/https_example/README.md), [Timer](apps/timer_example/README.md) |
| [Connectivity checks](#connectivity-checks) | Which exchanges can I test and how do I interpret the results? | [Application guide](apps/README.md), [Validation report](apps/conn_test_summary.md), [Resubscription test](apps/binance/binance_spot_resubscribe_test/README.md) |
| [Spot symbol providers](#spot-symbol-providers) | How do I find a pair and its trading rules? | [Binance](apps/binance/binance_spot_symbol_provider/README.md), [Hyperliquid](apps/hyperliquid/hyperliquid_spot_symbol_provider/README.md) |
| [Spot market data](#spot-market-data) | How does each feeder subscribe to quotes, trades and depth? | [Binance](apps/binance/binance_spot_feeder/README.md), [MEXC](apps/mexc/mexc_spot_feeder/README.md) |
| [Perpetual symbol providers](#perpetual-symbol-providers) | How does a consumer distinguish perpetuals from other contracts? | [Binance](apps/binance/binance_perp_symbol_provider/README.md), [Deribit](apps/deribit/deribit_perp_symbol_provider/README.md) |
| [Perpetual market data](#perpetual-market-data) | Which socket and instrument identifiers select each perpetual feed? | [Coinbase](apps/coinbase/coinbase_perp_feeder/README.md), [OKX](apps/okx/okx_perp_feeder/README.md) |
| [Working notes](#working-notes) | Which design decisions and validation tasks remain open? | [Work plans](TODO.md), [Execution proposal](src/asio_comm/current_work.md), [WebSocket review](src/asio_comm/ws_current_work.md) |

For release notes and contributor instructions, see
[Repository reference](#repository-reference). The [shared kit](#shared-kit) covers
building, testing and maintaining a Nomisma project.

## Proposed changes to the structure

- Keep the full exchange inventory in the
  [application guide](apps/README.md#exchange-coverage). In the
  [documentation index](docs/README.md), group the small examples with their client guides
  so readers can move directly from a protocol to a runnable example.
- Give the [communication notes](src/asio_comm/current_work.md) and
  [WebSocket notes](src/asio_comm/ws_current_work.md) heading levels so readers can navigate
  directly to the proposals and validation results.

## Current table of contents

Each document appears under one topic. Its section links follow the original order and
nesting.

### Overview

#### [asio_comm](README.md)

Introduces the module and the assembly context. Start here to find the build target and see
how event sources set the time that consumers read.

- [Components](README.md#components)
- [Example applications](README.md#example-applications)
- [Build](README.md#build)
- [Dependencies](README.md#dependencies)
- [Documentation](README.md#documentation)
- [License](README.md#license)

#### [Documentation](docs/README.md)

Links the client contracts, shared development guides and exchange examples. Use it to find
the reference for a particular component.

### Client contracts

#### [WebSocket](docs/asio_comm/web_socket.md)

Follow a connection through the session state diagram to see when commands are valid, which
callbacks run and how long received data remains usable.

- [State diagram](docs/asio_comm/web_socket.md#state-diagram)
- [Events](docs/asio_comm/web_socket.md#events)
  - [Client commands and lifetime](docs/asio_comm/web_socket.md#client-commands-and-lifetime)
  - [Connection completions](docs/asio_comm/web_socket.md#connection-completions)
  - [Read, control-frame and close completions](docs/asio_comm/web_socket.md#read-control-frame-and-close-completions)
  - [Timers and internal close request](docs/asio_comm/web_socket.md#timers-and-internal-close-request)
  - [Emitted delegate events](docs/asio_comm/web_socket.md#emitted-delegate-events)
- [Usage constraints and deferred work](docs/asio_comm/web_socket.md#usage-constraints-and-deferred-work)
- [Validation](docs/asio_comm/web_socket.md#validation)

#### [WebSocket Ping and heartbeats](docs/asio_comm/web_socket_ping.md)

Explains how control frames, exchange heartbeats and market data each signal different kinds
of activity. Use it to decide which timeouts belong in the subscriber.

- [Heartbeat responsibilities](docs/asio_comm/web_socket_ping.md#heartbeat-responsibilities)
- [Control Ping implementation](docs/asio_comm/web_socket_ping.md#control-ping-implementation)
  - [Parameters](docs/asio_comm/web_socket_ping.md#parameters)
  - [RFC and Beast behavior](docs/asio_comm/web_socket_ping.md#rfc-and-beast-behavior)
  - [Scheduling and ownership](docs/asio_comm/web_socket_ping.md#scheduling-and-ownership)
  - [Incoming traffic and passive Ping monitoring](docs/asio_comm/web_socket_ping.md#incoming-traffic-and-passive-ping-monitoring)
  - [Session cleanup](docs/asio_comm/web_socket_ping.md#session-cleanup)
- [Active Ping state machine](docs/asio_comm/web_socket_ping.md#active-ping-state-machine)
  - [Init](docs/asio_comm/web_socket_ping.md#init)
  - [waiting_to_ping](docs/asio_comm/web_socket_ping.md#waiting_to_ping)
  - [sending_ping](docs/asio_comm/web_socket_ping.md#sending_ping)
  - [send_done](docs/asio_comm/web_socket_ping.md#send_done)
  - [failed](docs/asio_comm/web_socket_ping.md#failed)
- [Exchange heartbeat requirements](docs/asio_comm/web_socket_ping.md#exchange-heartbeat-requirements)
- [Application heartbeat and subscriber integration](docs/asio_comm/web_socket_ping.md#application-heartbeat-and-subscriber-integration)
  - [Sending and order execution](docs/asio_comm/web_socket_ping.md#sending-and-order-execution)
  - [Data freshness](docs/asio_comm/web_socket_ping.md#data-freshness)
- [Validation and implementation boundaries](docs/asio_comm/web_socket_ping.md#validation-and-implementation-boundaries)

#### [HTTPS](docs/asio_comm/https.md)

Traces a request through a bounded queue and a verified TLS connection. Check the deadline
and callback rules before submitting another request from a response handler.

- [Requests and responses](docs/asio_comm/https.md#requests-and-responses)
- [Lifecycle and events](docs/asio_comm/https.md#lifecycle-and-events)
- [Parameters and deadlines](docs/asio_comm/https.md#parameters-and-deadlines)
- [Validation](docs/asio_comm/https.md#validation)

#### [Timer](docs/asio_comm/timer.md)

Shows how a one-shot timer suppresses a queued expiry after cancellation or replacement.
Read the lifetime rules before rearming a timer from its callback.

### Small examples

#### [Logging and relay example](apps/asio_comm_example/README.md)

Follow a message through a two-node relay and see how the application configures its console
logger in C++.

- [Build and run](apps/asio_comm_example/README.md#build-and-run)
- [Workflow](apps/asio_comm_example/README.md#workflow)
- [Configuration](apps/asio_comm_example/README.md#configuration)
- [Validation](apps/asio_comm_example/README.md#validation)

#### [WebSocket example](apps/web_socket_example/README.md)

Walks through connecting, optionally sending a message and closing after the first reply.
Use it to test a WebSocket endpoint.

- [Build and run](apps/web_socket_example/README.md#build-and-run)
- [Using the client](apps/web_socket_example/README.md#using-the-client)
  - [Parameters and headers](apps/web_socket_example/README.md#parameters-and-headers)
- [Validation](apps/web_socket_example/README.md#validation)

#### [HTTPS example](apps/https_example/README.md)

Runs successive GET requests on one connection to demonstrate sending from a response
callback and handling HTTP status codes.

#### [Timer example](apps/timer_example/README.md)

Shows how to produce a finite series of ticks by relaying each expiry and explicitly
rearming the timer.

### Connectivity checks

#### [Example applications](apps/README.md)

Pairs each market with a feeder and a symbol provider. Use the coverage tables to select an
application and the live check instructions to interpret exit codes and payload counts.

- [Live connectivity check](apps/README.md#live-connectivity-check)
- [Exchange coverage](apps/README.md#exchange-coverage)
- [Market-data feeders](apps/README.md#market-data-feeders)
  - [Hosting evidence](apps/README.md#hosting-evidence)
- [Symbol providers](apps/README.md#symbol-providers)
  - [Implementation and validation](apps/README.md#implementation-and-validation)
- [Diagnostics and general examples](apps/README.md#diagnostics-and-general-examples)

#### [Connectivity validation](apps/conn_test_summary.md)

Records one dated run with its settings, catalog checks and follow-up observations. Consult
it when comparing a fresh run with earlier results.

- [Market coverage](apps/conn_test_summary.md#market-coverage)
- [Application results](apps/conn_test_summary.md#application-results)
- [Crypto.com follow-up](apps/conn_test_summary.md#cryptocom-follow-up)

#### [Binance Spot resubscription test](apps/binance/binance_spot_resubscribe_test/README.md)

Demonstrates adding a second trade subscription from a receive callback while keeping the
original connection open.

- [Build and run](apps/binance/binance_spot_resubscribe_test/README.md#build-and-run)
- [What the tool exercises](apps/binance/binance_spot_resubscribe_test/README.md#what-the-tool-exercises)
- [Automated validation](apps/binance/binance_spot_resubscribe_test/README.md#automated-validation)

### Spot symbol providers

#### [Binance Spot symbol provider](apps/binance/binance_spot_symbol_provider/README.md)

Shows how to request spot permissions through WebSocket `exchangeInfo` and accommodate a
large catalog while retaining trading filters.

- [Build and run](apps/binance/binance_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/binance/binance_spot_symbol_provider/README.md#runtime-and-shutdown)
- [Request and response](apps/binance/binance_spot_symbol_provider/README.md#request-and-response)
- [Assembly and validation](apps/binance/binance_spot_symbol_provider/README.md#assembly-and-validation)

#### [bitFlyer Spot (Japan) symbol provider](apps/bitflyer/bitflyer_spot_symbol_provider/README.md)

Identifies the spot entries in the Japanese market list and explains which tick and lot
details require another source.

- [Build and run](apps/bitflyer/bitflyer_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/bitflyer/bitflyer_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/bitflyer/bitflyer_spot_symbol_provider/README.md#api-decisions)
- [Workflow and integration](apps/bitflyer/bitflyer_spot_symbol_provider/README.md#workflow-and-integration)

#### [Bitget Spot symbol provider](apps/bitget/bitget_spot_symbol_provider/README.md)

Explains how to fetch the complete V3 spot category and account for tokenized assets in the
result.

- [Build and run](apps/bitget/bitget_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/bitget/bitget_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/bitget/bitget_spot_symbol_provider/README.md#api-decisions)
- [Workflow and integration](apps/bitget/bitget_spot_symbol_provider/README.md#workflow-and-integration)

#### [Bybit Spot symbol provider](apps/bybit/bybit_spot_symbol_provider/README.md)

Describes the single V5 spot response and points out the price and lot filters to preserve.

- [Build and run](apps/bybit/bybit_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/bybit/bybit_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/bybit/bybit_spot_symbol_provider/README.md#api-decisions)
- [Workflow and integration](apps/bybit/bybit_spot_symbol_provider/README.md#workflow-and-integration)

#### [coinbase spot symbol provider](apps/coinbase/coinbase_spot_symbol_provider/README.md)

Shows how to obtain products and currencies from the first complete `status` message after
the subscription acknowledgement.

- [Build and run](apps/coinbase/coinbase_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/coinbase/coinbase_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/coinbase/coinbase_spot_symbol_provider/README.md#api-decisions)
- [Assembly integration](apps/coinbase/coinbase_spot_symbol_provider/README.md#assembly-integration)
- [Workflow and validation](apps/coinbase/coinbase_spot_symbol_provider/README.md#workflow-and-validation)

#### [Crypto.com Spot symbol provider](apps/crypto_com/crypto_com_spot_symbol_provider/README.md)

Identifies `CCY_PAIR` entries in the mixed instrument catalog so a consumer can select spot
pairs.

- [Build and run](apps/crypto_com/crypto_com_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/crypto_com/crypto_com_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/crypto_com/crypto_com_spot_symbol_provider/README.md#api-decisions)
- [Workflow and integration](apps/crypto_com/crypto_com_spot_symbol_provider/README.md#workflow-and-integration)

#### [Deribit spot symbol provider](apps/deribit/deribit_spot_symbol_provider/README.md)

Explains how to obtain active spot instruments and check their routing flags before choosing
a source for trades.

- [Build and run](apps/deribit/deribit_spot_symbol_provider/README.md#build-and-run)

#### [Gate Spot symbol provider](apps/gate/gate_spot_symbol_provider/README.md)

Locates the precision and trading status of each currency pair in the public spot catalog.

- [Build and run](apps/gate/gate_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/gate/gate_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/gate/gate_spot_symbol_provider/README.md#api-decisions)
- [Workflow and integration](apps/gate/gate_spot_symbol_provider/README.md#workflow-and-integration)

#### [HTX Spot symbol provider](apps/htx/htx_spot_symbol_provider/README.md)

Shows how to request a full symbol list, check its completeness and identify offline
entries.

- [Build and run](apps/htx/htx_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/htx/htx_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/htx/htx_spot_symbol_provider/README.md#api-decisions)
- [Workflow and integration](apps/htx/htx_spot_symbol_provider/README.md#workflow-and-integration)

#### [hyperliquid spot symbol provider](apps/hyperliquid/hyperliquid_spot_symbol_provider/README.md)

Connects the pair and token indexes in `spotMeta` to the identifiers used in WebSocket
subscriptions.

- [Build and run](apps/hyperliquid/hyperliquid_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/hyperliquid/hyperliquid_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/hyperliquid/hyperliquid_spot_symbol_provider/README.md#api-decisions)
- [Assembly integration](apps/hyperliquid/hyperliquid_spot_symbol_provider/README.md#assembly-integration)
- [Workflow and validation](apps/hyperliquid/hyperliquid_spot_symbol_provider/README.md#workflow-and-validation)

#### [kraken spot symbol provider](apps/kraken/kraken_spot_symbol_provider/README.md)

Uses the V2 instrument snapshot to discover asset definitions and pair names for the spot
feeder.

- [Build and run](apps/kraken/kraken_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/kraken/kraken_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/kraken/kraken_spot_symbol_provider/README.md#api-decisions)
- [Assembly integration](apps/kraken/kraken_spot_symbol_provider/README.md#assembly-integration)
- [Workflow and validation](apps/kraken/kraken_spot_symbol_provider/README.md#workflow-and-validation)

#### [KuCoin Spot symbol provider](apps/kucoin/kucoin_spot_symbol_provider/README.md)

Points to the price increment, base increment and minimum funds returned alongside each
hyphenated symbol.

- [Build and run](apps/kucoin/kucoin_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/kucoin/kucoin_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/kucoin/kucoin_spot_symbol_provider/README.md#api-decisions)
- [Workflow and integration](apps/kucoin/kucoin_spot_symbol_provider/README.md#workflow-and-integration)

#### [LBank Spot symbol provider](apps/lbank/lbank_spot_symbol_provider/README.md)

Explains why the provider requests `accuracy.do` to retrieve precision and minimum amounts
for each pair.

- [Build and run](apps/lbank/lbank_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/lbank/lbank_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/lbank/lbank_spot_symbol_provider/README.md#api-decisions)
- [Workflow and integration](apps/lbank/lbank_spot_symbol_provider/README.md#workflow-and-integration)

#### [MEXC Spot symbol provider](apps/mexc/mexc_spot_symbol_provider/README.md)

Shows where to find the trading filters in the JSON instrument catalog before subscribing to
the binary feed.

- [Build and run](apps/mexc/mexc_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/mexc/mexc_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/mexc/mexc_spot_symbol_provider/README.md#api-decisions)
- [Workflow and integration](apps/mexc/mexc_spot_symbol_provider/README.md#workflow-and-integration)

#### [OKX Spot symbol provider](apps/okx/okx_spot_symbol_provider/README.md)

Explains how to select the public spot catalog and read price ticks, lot sizes, minimum
sizes and instrument state.

- [Build and run](apps/okx/okx_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/okx/okx_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/okx/okx_spot_symbol_provider/README.md#api-decisions)
- [Workflow and integration](apps/okx/okx_spot_symbol_provider/README.md#workflow-and-integration)

#### [Upbit Spot (Singapore) symbol provider](apps/upbit/upbit_spot_symbol_provider/README.md)

Covers the Singapore market list and its warnings. Check which order rules require further
reference data.

- [Build and run](apps/upbit/upbit_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/upbit/upbit_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/upbit/upbit_spot_symbol_provider/README.md#api-decisions)
- [Workflow and integration](apps/upbit/upbit_spot_symbol_provider/README.md#workflow-and-integration)

#### [XT.com Spot symbol provider](apps/xt/xt_spot_symbol_provider/README.md)

Explains when a cached version can suppress the symbol list and which fields indicate API
availability.

- [Build and run](apps/xt/xt_spot_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/xt/xt_spot_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/xt/xt_spot_symbol_provider/README.md#api-decisions)
- [Workflow and integration](apps/xt/xt_spot_symbol_provider/README.md#workflow-and-integration)

### Spot market data

#### [Binance Spot feeder](apps/binance/binance_spot_feeder/README.md)

Maps stream names to quotes, trades and incremental depth. Use the subscription example to
combine multiple symbols on one socket.

- [Build and run](apps/binance/binance_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/binance/binance_spot_feeder/README.md#runtime-and-shutdown)
- [Configuration and streams](apps/binance/binance_spot_feeder/README.md#configuration-and-streams)
- [Assembly structure](apps/binance/binance_spot_feeder/README.md#assembly-structure)
- [Validation](apps/binance/binance_spot_feeder/README.md#validation)

#### [binance spot sbe feeder](apps/binance/binance_spot_sbe_feeder/README.md)

Explains the API key requirement and how the client identifies SBE templates alongside JSON
acknowledgements.

- [Build and run](apps/binance/binance_spot_sbe_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/binance/binance_spot_sbe_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/binance/binance_spot_sbe_feeder/README.md#api-decisions)
- [Assembly integration](apps/binance/binance_spot_sbe_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/binance/binance_spot_sbe_feeder/README.md#workflow-and-validation)

#### [Bitflyer Spot feeder](apps/bitflyer/bitflyer_spot_feeder/README.md)

Maps the depth option to two board channels so readers can distinguish the initial snapshot
from incremental updates.

- [Build and run](apps/bitflyer/bitflyer_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/bitflyer/bitflyer_spot_feeder/README.md#runtime-and-shutdown)
- [Configuration and subscriptions](apps/bitflyer/bitflyer_spot_feeder/README.md#configuration-and-subscriptions)
- [Assembly structure](apps/bitflyer/bitflyer_spot_feeder/README.md#assembly-structure)
- [Validation](apps/bitflyer/bitflyer_spot_feeder/README.md#validation)

#### [bitget spot feeder](apps/bitget/bitget_spot_feeder/README.md)

Describes how the V3 client batches topics and symbols within the request limits and
receives book snapshots and updates.

- [Build and run](apps/bitget/bitget_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/bitget/bitget_spot_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/bitget/bitget_spot_feeder/README.md#api-decisions)
- [Assembly integration](apps/bitget/bitget_spot_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/bitget/bitget_spot_feeder/README.md#workflow-and-validation)

#### [bybit spot feeder](apps/bybit/bybit_spot_feeder/README.md)

Explains why selecting ticker data adds a level-one order book subscription and how that
affects the request limit.

- [Build and run](apps/bybit/bybit_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/bybit/bybit_spot_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/bybit/bybit_spot_feeder/README.md#api-decisions)
- [Assembly integration](apps/bybit/bybit_spot_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/bybit/bybit_spot_feeder/README.md#workflow-and-validation)

#### [coinbase spot feeder](apps/coinbase/coinbase_spot_feeder/README.md)

Maps the command-line channels to public trades, batched level-two updates, tickers and
heartbeats on Coinbase Exchange.

- [Build and run](apps/coinbase/coinbase_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/coinbase/coinbase_spot_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/coinbase/coinbase_spot_feeder/README.md#api-decisions)
- [Assembly integration](apps/coinbase/coinbase_spot_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/coinbase/coinbase_spot_feeder/README.md#workflow-and-validation)

#### [crypto com spot feeder](apps/crypto_com/crypto_com_spot_feeder/README.md)

Shows how the depth subscription requests an initial book and subsequent `book.update`
messages on the public socket.

- [Build and run](apps/crypto_com/crypto_com_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/crypto_com/crypto_com_spot_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/crypto_com/crypto_com_spot_feeder/README.md#api-decisions)
- [Assembly integration](apps/crypto_com/crypto_com_spot_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/crypto_com/crypto_com_spot_feeder/README.md#workflow-and-validation)

#### [Deribit spot feeder](apps/deribit/deribit_spot_feeder/README.md)

Explains which feeds are available for native and Coinbase-routed pairs and how to check the
channel acknowledgement.

- [Build and run](apps/deribit/deribit_spot_feeder/README.md#build-and-run)

#### [gate spot feeder](apps/gate/gate_spot_feeder/README.md)

Compares batched quote and trade requests with the separate snapshot subscription for each
order book.

- [Build and run](apps/gate/gate_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/gate/gate_spot_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/gate/gate_spot_feeder/README.md#api-decisions)
- [Assembly integration](apps/gate/gate_spot_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/gate/gate_spot_feeder/README.md#workflow-and-validation)

#### [htx spot feeder](apps/htx/htx_spot_feeder/README.md)

Shows how the client handles compressed messages, answers heartbeat pings and records
channel names and compressed sizes.

- [Build and run](apps/htx/htx_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/htx/htx_spot_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/htx/htx_spot_feeder/README.md#api-decisions)
- [Assembly integration](apps/htx/htx_spot_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/htx/htx_spot_feeder/README.md#workflow-and-validation)

#### [hyperliquid spot feeder](apps/hyperliquid/hyperliquid_spot_feeder/README.md)

Explains how to select a spot pair by index and subscribe to its best quotes, trades and
level-two snapshots.

- [Build and run](apps/hyperliquid/hyperliquid_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/hyperliquid/hyperliquid_spot_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/hyperliquid/hyperliquid_spot_feeder/README.md#api-decisions)
- [Assembly integration](apps/hyperliquid/hyperliquid_spot_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/hyperliquid/hyperliquid_spot_feeder/README.md#workflow-and-validation)

#### [kraken spot feeder](apps/kraken/kraken_spot_feeder/README.md)

Covers V2 pair spelling, best-bid-and-ask triggers and the initial book snapshot that
precedes updates.

- [Build and run](apps/kraken/kraken_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/kraken/kraken_spot_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/kraken/kraken_spot_feeder/README.md#api-decisions)
- [Assembly integration](apps/kraken/kraken_spot_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/kraken/kraken_spot_feeder/README.md#workflow-and-validation)

#### [kucoin spot feeder](apps/kucoin/kucoin_spot_feeder/README.md)

Describes how the spot socket uses separate book subscriptions for top quotes and depth
snapshots.

- [Build and run](apps/kucoin/kucoin_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/kucoin/kucoin_spot_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/kucoin/kucoin_spot_feeder/README.md#api-decisions)
- [Assembly integration](apps/kucoin/kucoin_spot_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/kucoin/kucoin_spot_feeder/README.md#workflow-and-validation)

#### [lbank spot feeder](apps/lbank/lbank_spot_feeder/README.md)

Shows where to find quotes when the summary lacks a best bid and ask, and how heartbeat
replies preserve the ping token.

- [Build and run](apps/lbank/lbank_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/lbank/lbank_spot_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/lbank/lbank_spot_feeder/README.md#api-decisions)
- [Assembly integration](apps/lbank/lbank_spot_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/lbank/lbank_spot_feeder/README.md#workflow-and-validation)

#### [mexc spot feeder](apps/mexc/mexc_spot_feeder/README.md)

Explains how to identify Protobuf channels and byte counts in the log alongside JSON
subscription replies.

- [Build and run](apps/mexc/mexc_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/mexc/mexc_spot_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/mexc/mexc_spot_feeder/README.md#api-decisions)
- [Assembly integration](apps/mexc/mexc_spot_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/mexc/mexc_spot_feeder/README.md#workflow-and-validation)

#### [OKX Spot feeder](apps/okx/okx_spot_feeder/README.md)

Maps channel options to the public streams and explains what text ping and pong messages
tell the subscriber.

- [Build and run](apps/okx/okx_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/okx/okx_spot_feeder/README.md#runtime-and-shutdown)
- [Configuration and subscriptions](apps/okx/okx_spot_feeder/README.md#configuration-and-subscriptions)
- [Assembly structure](apps/okx/okx_spot_feeder/README.md#assembly-structure)
- [Validation](apps/okx/okx_spot_feeder/README.md#validation)

#### [upbit spot feeder](apps/upbit/upbit_spot_feeder/README.md)

Describes quote-first pair names and how the Singapore feed carries JSON snapshots and
updates in binary WebSocket frames.

- [Build and run](apps/upbit/upbit_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/upbit/upbit_spot_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/upbit/upbit_spot_feeder/README.md#api-decisions)
- [Assembly integration](apps/upbit/upbit_spot_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/upbit/upbit_spot_feeder/README.md#workflow-and-validation)

#### [xt spot feeder](apps/xt/xt_spot_feeder/README.md)

Shows how one command combines lower-case symbols with periodic snapshots and event-driven
trades.

- [Build and run](apps/xt/xt_spot_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/xt/xt_spot_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/xt/xt_spot_feeder/README.md#api-decisions)
- [Assembly integration](apps/xt/xt_spot_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/xt/xt_spot_feeder/README.md#workflow-and-validation)

### Perpetual symbol providers

#### [Binance USDⓈ-M perpetuals symbol provider](apps/binance/binance_perp_symbol_provider/README.md)

Explains how to identify tradable perpetuals in the full USDⓈ-M catalog and locate the tick
and lot filters.

- [Build and run](apps/binance/binance_perp_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/binance/binance_perp_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/binance/binance_perp_symbol_provider/README.md#api-decisions)
- [Workflow and integration](apps/binance/binance_perp_symbol_provider/README.md#workflow-and-integration)

#### [Bitget USDT perpetual symbol provider](apps/bitget/bitget_perp_symbol_provider/README.md)

Shows how the provider filters the USDT futures list by contract type while retaining price
and quantity rules.

- [Build and run](apps/bitget/bitget_perp_symbol_provider/README.md#build-and-run)

#### [Bybit linear perpetual symbol provider](apps/bybit/bybit_perp_symbol_provider/README.md)

Traces pagination of the linear catalog and explains which failures prevent publication of
an incomplete result.

- [Build and run](apps/bybit/bybit_perp_symbol_provider/README.md#build-and-run)

#### [Coinbase Global Derivatives perpetual symbol provider](apps/coinbase/coinbase_perp_symbol_provider/README.md)

Describes how the provider selects perpetual settlement across currencies in the public
futures list.

- [Build and run](apps/coinbase/coinbase_perp_symbol_provider/README.md#build-and-run)

#### [Crypto.com perpetual swap symbol provider](apps/crypto_com/crypto_com_perp_symbol_provider/README.md)

Identifies `PERPETUAL_SWAP` in the shared catalog and the contract specifications passed to
consumers.

- [Build and run](apps/crypto_com/crypto_com_perp_symbol_provider/README.md#build-and-run)

#### [deribit perp symbol provider](apps/deribit/deribit_perp_symbol_provider/README.md)

Shows how to fetch unexpired futures across currencies and leaves selection of perpetuals to
the consumer.

- [Build and run](apps/deribit/deribit_perp_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/deribit/deribit_perp_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/deribit/deribit_perp_symbol_provider/README.md#api-decisions)
- [Assembly integration](apps/deribit/deribit_perp_symbol_provider/README.md#assembly-integration)
- [Workflow and validation](apps/deribit/deribit_perp_symbol_provider/README.md#workflow-and-validation)

#### [Gate USDT perpetual symbol provider](apps/gate/gate_perp_symbol_provider/README.md)

Points to contract multipliers and funding parameters in the USDT settlement catalog.

- [Build and run](apps/gate/gate_perp_symbol_provider/README.md#build-and-run)

#### [HTX linear perpetual swap symbol provider](apps/htx/htx_perp_symbol_provider/README.md)

Explains how to retrieve linear swap contract codes, contract sizes and price ticks.

- [Build and run](apps/htx/htx_perp_symbol_provider/README.md#build-and-run)

#### [hyperliquid perp symbol provider](apps/hyperliquid/hyperliquid_perp_symbol_provider/README.md)

Describes the default perpetual exchange’s instrument universe and margin tables, and when
additional catalog requests are needed.

- [Build and run](apps/hyperliquid/hyperliquid_perp_symbol_provider/README.md#build-and-run)
- [Runtime and shutdown](apps/hyperliquid/hyperliquid_perp_symbol_provider/README.md#runtime-and-shutdown)
- [API decisions](apps/hyperliquid/hyperliquid_perp_symbol_provider/README.md#api-decisions)
- [Assembly integration](apps/hyperliquid/hyperliquid_perp_symbol_provider/README.md#assembly-integration)
- [Workflow and validation](apps/hyperliquid/hyperliquid_perp_symbol_provider/README.md#workflow-and-validation)

#### [Kraken perpetual futures symbol provider](apps/kraken/kraken_perp_symbol_provider/README.md)

Explains how to select linear and inverse perpetuals from a derivatives snapshot while
retaining asset metadata.

- [Build and run](apps/kraken/kraken_perp_symbol_provider/README.md#build-and-run)

#### [KuCoin perpetual futures symbol provider](apps/kucoin/kucoin_perp_symbol_provider/README.md)

Shows why the contract type identifies perpetuals even when an open contract has a scheduled
delisting date.

- [Build and run](apps/kucoin/kucoin_perp_symbol_provider/README.md#build-and-run)

#### [LBank linear perpetual symbol provider](apps/lbank/lbank_perp_symbol_provider/README.md)

Describes the timestamp header and category used to request the V3 linear contract list.

- [Build and run](apps/lbank/lbank_perp_symbol_provider/README.md#build-and-run)

#### [MEXC perpetual futures symbol provider](apps/mexc/mexc_perp_symbol_provider/README.md)

Identifies the futures type used to filter contract details and locate settlement currencies
and trading units.

- [Build and run](apps/mexc/mexc_perp_symbol_provider/README.md#build-and-run)

#### [OKX perpetual swap symbol provider](apps/okx/okx_perp_symbol_provider/README.md)

Covers the public `SWAP` instrument query and the contract values and lot sizes needed to
interpret quantities.

- [Build and run](apps/okx/okx_perp_symbol_provider/README.md#build-and-run)

#### [XT USDT perpetual symbol provider](apps/xt/xt_perp_symbol_provider/README.md)

Shows how the provider selects perpetuals from the USD-margined catalog and retains
precision and limit fields.

- [Build and run](apps/xt/xt_perp_symbol_provider/README.md#build-and-run)

### Perpetual market data

#### [Binance perpetual futures feeder](apps/binance/binance_perp_feeder/README.md)

Documents individual trades, book tickers and incremental depth on the USDⓈ-M socket,
including the observed behavior of the raw trade stream.

- [Build and run](apps/binance/binance_perp_feeder/README.md#build-and-run)
- [Configuration and streams](apps/binance/binance_perp_feeder/README.md#configuration-and-streams)
- [Assembly structure](apps/binance/binance_perp_feeder/README.md#assembly-structure)
- [Validation](apps/binance/binance_perp_feeder/README.md#validation)

#### [Bitget USDT perpetual feeder](apps/bitget/bitget_perp_feeder/README.md)

Explains how the V3 request selects USDT futures and combines the chosen topics in one
subscription.

- [Build and run](apps/bitget/bitget_perp_feeder/README.md#build-and-run)

#### [Bybit linear perpetual feeder](apps/bybit/bybit_perp_feeder/README.md)

Shows how the linear ticker already supplies the best bid and ask alongside the separate
trade and order book streams.

- [Build and run](apps/bybit/bybit_perp_feeder/README.md#build-and-run)

#### [Coinbase Global Derivatives perpetual feeder](apps/coinbase/coinbase_perp_feeder/README.md)

Uses the Global Derivatives socket to demonstrate checking every requested JSON-RPC channel
in the acknowledgement.

- [Build and run](apps/coinbase/coinbase_perp_feeder/README.md#build-and-run)

#### [Crypto.com perpetual swap feeder](apps/crypto_com/crypto_com_perp_feeder/README.md)

Describes how swap identifiers select contracts on the shared public socket and when to
subscribe and answer heartbeats.

- [Build and run](apps/crypto_com/crypto_com_perp_feeder/README.md#build-and-run)

#### [Deribit perpetual futures feeder](apps/deribit/deribit_perp_feeder/README.md)

Covers the public JSON-RPC subscription for perpetual contracts and the difference between
public and authenticated trade intervals.

- [Build and run](apps/deribit/deribit_perp_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/deribit/deribit_perp_feeder/README.md#runtime-and-shutdown)
- [Configuration and subscriptions](apps/deribit/deribit_perp_feeder/README.md#configuration-and-subscriptions)
- [Assembly structure](apps/deribit/deribit_perp_feeder/README.md#assembly-structure)
- [Validation](apps/deribit/deribit_perp_feeder/README.md#validation)

#### [Gate USDT perpetual feeder](apps/gate/gate_perp_feeder/README.md)

Explains how the settlement path selects USDT contracts and why incremental book updates
require a request per contract.

- [Build and run](apps/gate/gate_perp_feeder/README.md#build-and-run)

#### [HTX linear perpetual swap feeder](apps/htx/htx_perp_feeder/README.md)

Traces uppercase linear swap codes through subscription, gzip decompression and application
heartbeat handling.

- [Build and run](apps/htx/htx_perp_feeder/README.md#build-and-run)

#### [hyperliquid perp feeder](apps/hyperliquid/hyperliquid_perp_feeder/README.md)

Relates the default perpetual market’s metadata names to the quote, trade and book snapshot
subscriptions.

- [Build and run](apps/hyperliquid/hyperliquid_perp_feeder/README.md#build-and-run)
- [Runtime and shutdown](apps/hyperliquid/hyperliquid_perp_feeder/README.md#runtime-and-shutdown)
- [API decisions](apps/hyperliquid/hyperliquid_perp_feeder/README.md#api-decisions)
- [Assembly integration](apps/hyperliquid/hyperliquid_perp_feeder/README.md#assembly-integration)
- [Workflow and validation](apps/hyperliquid/hyperliquid_perp_feeder/README.md#workflow-and-validation)

#### [Kraken perpetual futures feeder](apps/kraken/kraken_perp_feeder/README.md)

Shows how to request derivatives snapshots for linear and inverse contract identifiers on
the Unified WebSocket.

- [Build and run](apps/kraken/kraken_perp_feeder/README.md#build-and-run)

#### [KuCoin perpetual futures feeder](apps/kucoin/kucoin_perp_feeder/README.md)

Explains how to request futures tickers with level-one quotes and select deeper book
snapshots separately.

- [Build and run](apps/kucoin/kucoin_perp_feeder/README.md#build-and-run)

#### [LBank linear perpetual feeder](apps/lbank/lbank_perp_feeder/README.md)

Shows how to construct timestamped subscriptions for uppercase contract identifiers on the
linear channel.

- [Build and run](apps/lbank/lbank_perp_feeder/README.md#build-and-run)

#### [MEXC perpetual futures feeder](apps/mexc/mexc_perp_feeder/README.md)

Describes the contract socket’s JSON subscriptions, including the request for uncompressed
depth snapshots.

- [Build and run](apps/mexc/mexc_perp_feeder/README.md#build-and-run)

#### [OKX perpetual swap feeder](apps/okx/okx_perp_feeder/README.md)

Covers swap identifiers, trade quantities in contracts and the messages included in shutdown
statistics.

- [Build and run](apps/okx/okx_perp_feeder/README.md#build-and-run)
- [Shutdown and statistics](apps/okx/okx_perp_feeder/README.md#shutdown-and-statistics)

#### [XT USDT perpetual feeder](apps/xt/xt_perp_feeder/README.md)

Explains the subscription method, compression negotiation and update identifiers on the
incremental futures book.

- [Build and run](apps/xt/xt_perp_feeder/README.md#build-and-run)

### Working notes

#### [TODO](TODO.md)

Lists proposals for scheduling live checks and publishing their results. Use it to locate
outstanding automation work.

- [Work plans](TODO.md#work-plans)
- [Connectivity automation](TODO.md#connectivity-automation)

#### [Communication work status and execution/simulation proposal](src/asio_comm/current_work.md)

Records the completed communication examples and explores how execution, timers and
simulated time might share a contract.

- [HTTPS and Timer — COMPLETE (2026-11-05)](src/asio_comm/current_work.md#https-timer-completion)
- [Final phase validation — 2026-11-05](src/asio_comm/current_work.md#phase-validation)
- [5. Timer cancellation and lifetime](src/asio_comm/current_work.md#timer-cancellation)

#### [WebSocket work status](src/asio_comm/ws_current_work.md)

Tracks WebSocket investigations by issue, including callback re-entry, payload limits,
heartbeat behavior and the evidence behind each conclusion.

- [WS-01. Mechanical source cleanup](src/asio_comm/ws_current_work.md#ws-01)
- [WS-02. State names, lifetime, and terminal cleanup](src/asio_comm/ws_current_work.md#ws-02)
- [WS-03. Send re-entry investigation](src/asio_comm/ws_current_work.md#ws-03)
- [WS-04. Parameter validation and update rules](src/asio_comm/ws_current_work.md#ws-04)
- [WS-05. Large messages and payload limits](src/asio_comm/ws_current_work.md#ws-05)
- [WS-06. Heartbeats, deadlines, and connection-loss detection](src/asio_comm/ws_current_work.md#ws-06)
- [WS-08. Exception guarantees](src/asio_comm/ws_current_work.md#ws-08)
- [WS-09. Optional ownership and dependency changes](src/asio_comm/ws_current_work.md#ws-09)

### Repository reference

#### [Changelog](CHANGELOG.md)

Tracks transport changes, exchange support and dependency updates. Use the release entries
to check when a client behavior changed.

- [Unreleased](CHANGELOG.md#unreleased)
- [0.14.0 - 2026-12-24](CHANGELOG.md#0140---2026-12-24)
- [0.13.0 - 2026-12-24](CHANGELOG.md#0130---2026-12-24)
- [0.12.2 - 2026-12-22](CHANGELOG.md#0122---2026-12-22)
- [0.12.1 - 2026-12-20](CHANGELOG.md#0121---2026-12-20)
- [0.12.0 - 2026-12-16](CHANGELOG.md#0120---2026-12-16)
- [0.11.4 - 2026-12-13](CHANGELOG.md#0114---2026-12-13)
- [0.11.3 - 2026-12-10](CHANGELOG.md#0113---2026-12-10)
- [0.11.2 - 2026-12-09](CHANGELOG.md#0112---2026-12-09)
- [0.11.1 - 2026-12-09](CHANGELOG.md#0111---2026-12-09)
- [0.11.0 - 2026-12-08](CHANGELOG.md#0110---2026-12-08)
- [0.10.3 - 2026-12-03](CHANGELOG.md#0103---2026-12-03)
- [0.10.2 - 2026-12-03](CHANGELOG.md#0102---2026-12-03)
- [0.10.1 - 2026-12-03](CHANGELOG.md#0101---2026-12-03)
- [0.10.0 - 2026-12-02](CHANGELOG.md#0100---2026-12-02)
- [0.9.0 - 2026-12-02](CHANGELOG.md#090---2026-12-02)
- [0.8.0 - 2026-12-02](CHANGELOG.md#080---2026-12-02)
- [0.7.1 - 2026-12-02](CHANGELOG.md#071---2026-12-02)
- [0.7.0 - 2026-12-02](CHANGELOG.md#070---2026-12-02)
- [0.6.2 - 2026-11-24](CHANGELOG.md#062---2026-11-24)
- [0.6.1 - 2026-11-12](CHANGELOG.md#061---2026-11-12)
  - [Changed](CHANGELOG.md#changed)
- [0.6.0 - 2026-11-12](CHANGELOG.md#060---2026-11-12)
  - [Changed](CHANGELOG.md#changed-1)
- [0.5.0 - 2026-11-11](CHANGELOG.md#050---2026-11-11)
  - [Changed](CHANGELOG.md#changed-2)
- [0.4.0 - 2026-11-11](CHANGELOG.md#040---2026-11-11)
  - [Changed](CHANGELOG.md#changed-3)
  - [Upgrade](CHANGELOG.md#upgrade)
- [0.3.1 - 2026-11-08](CHANGELOG.md#031---2026-11-08)
  - [Changed](CHANGELOG.md#changed-4)
- [0.3.0 - 2026-11-08](CHANGELOG.md#030---2026-11-08)
  - [Changed](CHANGELOG.md#changed-5)
  - [Fixed](CHANGELOG.md#fixed)
  - [Upgrade](CHANGELOG.md#upgrade-1)
- [0.2.0 - 2026-11-05](CHANGELOG.md#020---2026-11-05)
  - [Added](CHANGELOG.md#added)
  - [Changed](CHANGELOG.md#changed-6)
  - [Removed](CHANGELOG.md#removed)
- [0.1.0 - 2026-10-29](CHANGELOG.md#010---2026-10-29)
  - [Added](CHANGELOG.md#added-1)

#### [AGENTS.md](AGENTS.md)

Identifies the transport clients, examples and dependencies that belong to the communication
layer.

#### [CLAUDE.md](CLAUDE.md)

Directs Claude to the same repository instructions so contributors maintain one set of
rules.

### Shared kit

#### [Shared docs](docs/kit/README.md)

Indexes the guides shared across Nomisma projects. Start here for questions about the build
system or repository layout.

#### [Build](docs/kit/build.md)

Explains the toolchain, presets, tests and installation steps. Use it to reproduce a build
or investigate a failed check.

- [Commands](docs/kit/build.md#commands)
- [Toolchain](docs/kit/build.md#toolchain)
- [Python environment](docs/kit/build.md#python-environment)
  - [Native Python wheels](docs/kit/build.md#native-python-wheels)
- [Presets](docs/kit/build.md#presets)
- [Selecting apps by preset](docs/kit/build.md#selecting-apps-by-preset)
- [compile_commands.json](docs/kit/build.md#compile_commandsjson)
- [The CMake kit](docs/kit/build.md#the-cmake-kit)
- [Dependencies](docs/kit/build.md#dependencies)
- [App configuration collection](docs/kit/build.md#app-configuration-collection)
- [Modules](docs/kit/build.md#modules)
- [Tests](docs/kit/build.md#tests)
- [Install and use](docs/kit/build.md#install-and-use)
- [Versioning](docs/kit/build.md#versioning)
- [Checks and CI](docs/kit/build.md#checks-and-ci)
- [Git hooks](docs/kit/build.md#git-hooks)

#### [Conventions](docs/kit/conventions.md)

Sets the names and locations of C++ declarations, source files, modules and CMake targets.

- [C++ identifiers](docs/kit/conventions.md#c-identifiers)
- [Files, directories, includes, modules, tests](docs/kit/conventions.md#files-directories-includes-modules-tests)
- [CMake names](docs/kit/conventions.md#cmake-names)
- [Enforcement](docs/kit/conventions.md#enforcement)

#### [How to add code](docs/kit/howto.md)

Gives step-by-step instructions for adding code, dependencies and tests, then preparing a
release.

- [A library](docs/kit/howto.md#a-library)
- [A module](docs/kit/howto.md#a-module)
- [An app](docs/kit/howto.md#an-app)
- [A unit test suite](docs/kit/howto.md#a-unit-test-suite)
- [Library usage integration tests](docs/kit/howto.md#library-usage-integration-tests)
- [A Python package](docs/kit/howto.md#a-python-package)
- [A dependency](docs/kit/howto.md#a-dependency)
- [An experiment](docs/kit/howto.md#an-experiment)
- [A release](docs/kit/howto.md#a-release)

#### [CMake kit](cmake/kit/README.md)

Documents the CMake helpers and their arguments. Consult it when declaring targets or
exporting a package.

#### [tools/kit](tools/kit/README.md)

Lists the checks, Git hooks and maintenance scripts and explains when to run each one.

#### [Agent rules](docs/kit/agents.md)

Defines the common build, editing and verification rules that each repository imports into
its agent instructions.

- [Build and test](docs/kit/agents.md#build-and-test)
- [Layout](docs/kit/agents.md#layout)
- [Adding code](docs/kit/agents.md#adding-code)
- [Rules](docs/kit/agents.md#rules)

#### [New repos from the template](docs/kit/new_repo.md)

Walks maintainers through creating a project, choosing its license and synchronizing shared
files with the template.

- [How the feature works](docs/kit/new_repo.md#how-the-feature-works)
- [One-time setup](docs/kit/new_repo.md#one-time-setup)
- [Creating a repo](docs/kit/new_repo.md#creating-a-repo)
- [Licensing](docs/kit/new_repo.md#licensing)
  - [Test creation locally](docs/kit/new_repo.md#test-creation-locally)
- [Per-repo settings](docs/kit/new_repo.md#per-repo-settings)
- [Keeping repos in sync](docs/kit/new_repo.md#keeping-repos-in-sync)

#### [License choices](tools/kit/licenses/README.md)

Explains which notices apply to the shared kit and project code. Check the
[project policy](project_license.json) and [repository license](LICENSE) for this checkout.
