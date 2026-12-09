# Example applications

[Project overview and shared build instructions](../README.md)

Exchange applications live under `apps/<exchange>/<app>/` (for example, `apps/binance/binance_spot_feeder/`).
Executable and CMake target names are unchanged. General examples stay directly under `apps/`.

Feeders and symbol providers are included in the default builds for `complete`, `release`,
`clang`, `asan`, and `ci`. The `dev` default build skips them, including `./bootstrap.sh dev`,
but each target remains available explicitly:

```sh
cmake --preset dev
cmake --build --preset dev --target binance_spot_feeder binance_spot_symbol_provider
```

Group targets build all feeders or all symbol providers, including in `dev`:

```sh
cmake --build --preset dev --target feeders
cmake --build --preset dev --target providers
# Build both groups together:
cmake --build --preset dev --target feeders providers
```

These targets do not change which apps participate in a preset's default build.

## Live connectivity check

[Latest saved connectivity test summary](conn_test_summary.md).

Run [conn_test.sh](../tools/asio_comm/conn_test.sh) **from a configured asio_comm build directory**:

```sh
cd build/dev
../../tools/asio_comm/conn_test.sh --build
# Use existing binaries and adjust the sampling time:
../../tools/asio_comm/conn_test.sh --feeder-sec 3 --provider-sec 10 --delay-sec 10
```

The script reads the feeder and provider targets from the CMake-generated `apps/conn_test_apps.txt`
and runs the registered binaries sequentially in name order. For an older build directory without
a target list, a run without `--build` matches existing binaries against the current app directories.
`--build` first builds both group targets (four jobs by default; override with
`CMAKE_BUILD_PARALLEL_LEVEL`) and requires every registered binary. Without it, only already-built targets are covered. The current
directory must contain a matching asio_comm `CMakeCache.txt`; the script does not choose a preset.
It requires Bash, standard Linux utilities and GNU `timeout` (or `gnutimeout`).

Defaults are **2 seconds per feeder**, **10 seconds per provider**, and **10 seconds between runs**.
App runtime starts after connection; providers exit earlier when their catalog is written.
`--timeout-sec` separately bounds the entire process (default **60 seconds**): SIGTERM on expiry,
then SIGKILL after five seconds if needed. Ctrl+C stops the active application and leaves a partial
report. Each run writes `conn_test_results/<UTC timestamp>-<unique suffix>/summary.md` with
per-app stdout/stderr links, elapsed time, exit code, message count and payload bytes.
Elapsed times use monotonic Linux uptime, so system-clock adjustments do not distort durations.

Feeders emit `CONN_STATS messages=N payload_bytes=N` on stderr after callbacks drain. Counts
cover payloads relayed to their output nodes, possibly including acknowledgements/heartbeats;
control frames, log formatting and transport overhead are excluded. HTX counts the gzip payload
received by the application. XT futures counts the message after WebSocket decompression. Providers retain their existing `Received N bytes` diagnostic.
The script checks completion and nonempty payloads without parsing JSON or validating markets.

Results are `PASS`, `FAIL`, `NO_DATA`, `TIMEOUT`, or `SKIP`; interruption marks the active row
`INTERRUPTED`. A feeder that connects but receives nothing is `NO_DATA`, not necessarily broken:
the two-second default is still a short sample, and Crypto.com intentionally delays subscription by one
second. Increase `--feeder-sec` when investigating an empty sample. Binance SBE is skipped when
`BINANCE_SBE_API_KEY` is absent. Script exit codes are **0** for passes/explicit skips, **1** when
any check fails, has no data or times out, **2** for usage/build errors, and **130/143** for SIGINT/SIGTERM.
The `asio_comm_conn_test_runner` test uses fake executables and never contacts exchanges.

## Exchange coverage

The tables cover the 32 exchange and instrument combinations in the market registry. Each has a feeder and
a symbol provider. Binance Spot also has an SBE feeder that shares the Spot catalog.

Data-freshness monitoring belongs to each subscriber. Application heartbeats and acknowledgements
arrive as ordinary WebSocket messages, so only the subscriber can decide which messages refresh
its data deadline. The examples do not currently implement a subscriber freshness timer; use
[`nom::timer`](../docs/asio_comm/timer.md) for that policy. Control-Ping monitoring remains a
separate [WebSocket connection policy](../docs/asio_comm/web_socket_ping.md).

## Market-data feeders

These public WebSocket examples use Assembly/relay. JSON feeds log raw payloads; binary feeds log
only message type and size. Basic string checks identify API errors and heartbeats. They do not
construct a market-data model, reconstruct order books,
or automatically reconnect. App names link to their build instructions, configuration and workflows;
source comments explain subscription limits and API decisions.

Application heartbeat and subscription-pacing waits use [`nom::timer`](../docs/asio_comm/timer.md).
Cancellation suppresses pending callbacks, including expiries already queued for delivery.

Every feeder accepts `--exit-after-sec SECONDS`: omitted means unlimited, a positive value counts
from the completed WebSocket handshake (independent of received data), and `0` closes immediately
after connection before subscribing. Connection setup retains its separate WebSocket deadline.
Ctrl+C (`SIGINT`) and `SIGTERM` work during setup and streaming. Intentional stops exit **0**;
connection failures and unexpected disconnects exit **1**. Stops cancel owned timers and signal
waits, close the transport, drain callbacks and flush logs; they do not wait for a WebSocket closing
handshake. The `asio_comm_feeder_exit` integration suite checks this contract for all feeders using
local TLS peers.

Feeders use the `app_terminator` Assembly node from [common_app_nodes.h](common_app_nodes.h),
before every other stop handler. It owns signals, an optional `nom::timer` and the exit result; clients
relay connection/failure events and own their exchange-specific timers. Relay forwarding starts after
the originating node, so this ordering is required for the stop command to reach every interested node.

Frequencies below describe exchange publication intervals, not guaranteed delivery latency.
Event-driven streams can be silent when nothing changes. Locations concern serving infrastructure,
not company headquarters; see the dated [hosting evidence](#hosting-evidence) below.

| Exchange | Feeder app | Data, format and frequency | Possible hosting location |
| --- | --- | --- | --- |
| Binance Spot | [binance_spot_feeder](binance/binance_spot_feeder/README.md) | Best bid/ask (`bookTicker`) and individual trades (`trade`), event-driven; incremental depth at **100 ms** by default (`depth@100ms`), or **1000 ms** with `depth`. Raw JSON event objects; depth levels are `[price, quantity]` string pairs. [Stream specification](https://github.com/binance/binance-spot-api-docs/blob/master/web-socket-streams.md). | **AWS Tokyo, `ap-northeast-1`**: current `stream.binance.com` DNS addresses map to this region. Endpoint observation, not matching-engine proof. |
| Binance Spot (SBE) | [binance_spot_sbe_feeder](binance/binance_spot_sbe_feeder/README.md) | SBE trades and best bid/ask (event-driven), depth changes (20 ms). Logs only template name/ID and byte count; JSON control replies are identified as `JSON:control`. Requires `BINANCE_SBE_API_KEY` (Ed25519). See app README for official references and limits. | Not verified. |
| Binance USDⓈ-M perpetuals (default: USDT-margined BTCUSDT) | [binance_perp_feeder](binance/binance_perp_feeder/README.md) | Best bid/ask (`bookTicker`), individual trades (`trade`), and incremental depth at **100 ms** by default; plain `depth` uses the server default. Raw JSON event objects and `[price, quantity]` depth pairs. Book ticker is event-driven; raw trade timing has no published guarantee. [Public stream catalog](https://developers.binance.com/en/docs/catalog/core-trading-derivatives-trading-usd-s-m-futures/api/ws-streams/public). Raw `trade` is an observed, undocumented channel; see the app README's dated verification. | **AWS Tokyo, `ap-northeast-1`**: independently checked `fstream.binance.com` DNS addresses map to this region. Endpoint observation, not matching-engine proof. |
| Coinbase | [coinbase_spot_feeder](coinbase/coinbase_spot_feeder/README.md) | Spot ticker/BBO, individual matches and full-book snapshot then `level2_batch` changes (50 ms). JSON objects; heartbeat every second. See app README for official references and limits. | Not verified. |
| Coinbase Global Derivatives perpetuals | [coinbase_perp_feeder](coinbase/coinbase_perp_feeder/README.md) | ticker, trades, book. Default `BTC_USDC-PERPETUAL`. | Unverified. |
| Upbit | [upbit_spot_feeder](upbit/upbit_spot_feeder/README.md) | Singapore Spot: ticker, trades and order-book snapshots in full-field JSON, initially and on updates. Uses `SGD-BTC` and the regional endpoint; publication follows channel events. See app README for official references and limits. | Not verified. |
| OKX Spot | [okx_spot_feeder](okx/okx_spot_feeder/README.md) | Ticker/BBO at most once per **100 ms** on changes; trades pushed on executions, potentially aggregating matches; **400-level** book snapshot then **100 ms** changes. JSON `arg`/`data` envelope, with `action` for books; levels contain price, size and auxiliary fields. [Tickers](https://www.okx.com/docs-v5/en/#order-book-trading-market-data-ws-tickers-channel), [trades](https://www.okx.com/docs-v5/en/#order-book-trading-market-data-ws-trades-channel), [books](https://www.okx.com/docs-v5/en/#order-book-trading-market-data-ws-order-book-channel). | **Hong Kong is a candidate**, supported by historical AWS/Alibaba Cloud infrastructure evidence. Current `ws.okx.com` resolves through Cloudflare; its origin cloud, region and facility are unconfirmed. See evidence below. |
| OKX perpetual swaps | [okx_perp_feeder](okx/okx_perp_feeder/README.md) | Swap tickers, trades in contracts, and 400-level book snapshots followed by changes at 100 ms intervals. Defaults to `BTC-USDT-SWAP`. | Same public `ws.okx.com` endpoint as OKX Spot. |
| Bybit | [bybit_spot_feeder](bybit/bybit_spot_feeder/README.md) | V5 Spot ticker plus level-1 BBO snapshots, public trades and 50-level book snapshot/deltas (20 ms). JSON; separate application ping. See app README for official references and limits. | Not verified. |
| Bybit linear perpetuals | [bybit_perp_feeder](bybit/bybit_perp_feeder/README.md) | tickers, publicTrade, orderbook.50. Default `BTCUSDT`. | Unverified. |
| Bitget | [bitget_spot_feeder](bitget/bitget_spot_feeder/README.md) | V3 Spot ticker/BBO (200 ms), public trades (event-driven), full book snapshot then changes (50 ms). JSON `arg`/`data` envelopes. See app README for official references and limits. | Not verified. |
| Bitget USDT perpetuals | [bitget_perp_feeder](bitget/bitget_perp_feeder/README.md) | ticker, publicTrade, books. Default `BTCUSDT`. | Unverified. |
| Gate | [gate_spot_feeder](gate/gate_spot_feeder/README.md) | Spot book ticker (10 ms), trades (event-driven) and 20-level snapshots (100 ms). JSON channel/event/result envelopes. See app README for official references and limits. | Not verified. |
| Gate USDT perpetuals | [gate_perp_feeder](gate/gate_perp_feeder/README.md) | futures.book_ticker, futures.trades, futures.order_book_update. Default `BTC_USDT`. | Unverified. |
| KuCoin | [kucoin_spot_feeder](kucoin/kucoin_spot_feeder/README.md) | Public V2 Spot ticker, level-1 BBO and trades (event-driven), 50-level book snapshots (100 ms). JSON `T`/`d` envelopes; current public endpoint needs no Classic bullet token. See app README for official references and limits. | Not verified. |
| KuCoin perpetual futures | [kucoin_perp_feeder](kucoin/kucoin_perp_feeder/README.md) | ticker and obu (level 1), trade, obu (50 levels). Default `XBTUSDTM`. | Unverified. |
| MEXC | [mexc_spot_feeder](mexc/mexc_spot_feeder/README.md) | Spot aggregated-delivery BBO, deals and depth channels (100 ms), encoded with Protobuf. Logs only wrapper channel/type and message byte count. See app README for official references and limits. | Not verified. |
| MEXC perpetual futures | [mexc_perp_feeder](mexc/mexc_perp_feeder/README.md) | sub.ticker, sub.deal, sub.depth.full (5 levels). Default `BTC_USDT`. | Unverified. |
| HTX | [htx_spot_feeder](htx/htx_spot_feeder/README.md) | Spot BBO/trades and ungrouped book snapshots, gzip-compressed JSON. Logs only channel/type and compressed byte count; inflates to handle heartbeat/error tokens. Requires zlib. See app README for official references and limits. | Not verified. |
| HTX linear perpetual swaps | [htx_perp_feeder](htx/htx_perp_feeder/README.md) | bbo, trade.detail, depth.step0. Default `BTC-USDT`. | Unverified. |
| Crypto.com | [crypto_com_spot_feeder](crypto_com/crypto_com_spot_feeder/README.md) | Spot ticker/BBO, trades and ten-level books; JSON method/result/data envelopes. One batched subscription and server-initiated application heartbeats. See app README for official references and limits. | Not verified. |
| Crypto.com perpetual swaps | [crypto_com_perp_feeder](crypto_com/crypto_com_perp_feeder/README.md) | ticker, trade, book (10 levels). Default `BTCUSD-PERP`. | Unverified. |
| Kraken | [kraken_spot_feeder](kraken/kraken_spot_feeder/README.md) | V2 Spot BBO-triggered ticker, trades and 100-level book snapshot then updates; event-driven JSON channel/type/data envelopes. See app README for official references and limits. | Not verified. |
| Kraken perpetual futures | [kraken_perp_feeder](kraken/kraken_perp_feeder/README.md) | ticker, trade, book (100 levels). Default `PF_XBTUSD`. | Unverified. |
| LBank | [lbank_spot_feeder](lbank/lbank_spot_feeder/README.md) | Spot tick summary, trades and 100-level depth snapshots; JSON objects. Publication intervals are not specified by the linked reference. Echoes application heartbeat tokens. See app README for official references and limits. | Not verified. |
| LBank linear perpetuals | [lbank_perp_feeder](lbank/lbank_perp_feeder/README.md) | tick, trade, depth (25 levels). Default `BTCUSDT`. | Unverified. |
| XT.com | [xt_spot_feeder](xt/xt_spot_feeder/README.md) | Spot ticker (1 s), individual trades (event-driven), 20-level depth snapshots (1 s). JSON topic/event/data envelopes and text ping/pong. See app README for official references and limits. | Not verified. |
| XT USDT perpetuals | [xt_perp_feeder](xt/xt_perp_feeder/README.md) | agg_ticker, trade, depth_update (100 ms). Default `btc_usdt`. | Unverified. |
| bitFlyer Spot (Japan) | [bitflyer_spot_feeder](bitflyer/bitflyer_spot_feeder/README.md) | Ticker/BBO, executions, board snapshots and changes. JSON-RPC `channelMessage`, with an object or execution array in `params.message`. Executions and board changes are event-driven; ticker/snapshot publication is throttled without a documented fixed interval. [Ticker](https://bf-lightning-api.readme.io/docs/realtime-ticker), [executions](https://bf-lightning-api.readme.io/docs/realtime-executions), [board changes](https://bf-lightning-api.readme.io/docs/realtime-board), [snapshots](https://bf-lightning-api.readme.io/docs/realtime-board-snapshot). | **Azure Japan East (`japaneast`), Tokyo/Saitama**: observed WebSocket DNS chain names that region. Exact facility and matching-engine location are unverified. |
| Deribit perpetuals (default: inverse BTC-PERPETUAL) | [deribit_perp_feeder](deribit/deribit_perp_feeder/README.md) | Ticker/BBO and contract statistics, trade arrays, full-depth book snapshot then changes. JSON-RPC `subscription` notifications in `params.data`; book entries are `[action, price, amount]`. All selected channels use **100 ms** aggregation. [Ticker](https://docs.deribit.com/subscriptions/market-data/tickerinstrument_nameinterval), [trades](https://docs.deribit.com/subscriptions/trades/tradesinstrument_nameinterval), [book](https://docs.deribit.com/subscriptions/orderbook/bookinstrument_nameinterval). | **Equinix LD4, Slough, UK**: [exchange-confirmed infrastructure](https://support.deribit.com/hc/en-us/articles/25944617582877-Server-Infrastructure). The example uses the public, load-balanced `www.deribit.com` endpoint. |
| Deribit spot | [deribit_spot_feeder](deribit/deribit_spot_feeder/README.md) | ticker, trades, book. Default `BTC_USDT`. | Unverified. |
| Hyperliquid Spot | [hyperliquid_spot_feeder](hyperliquid/hyperliquid_spot_feeder/README.md) | BBO and trades, plus L2 book snapshots at least 500 ms apart. JSON channel/data envelopes; spot pair indexes come from `spotMeta`. See app README for official references and limits. | Not verified. |
| Hyperliquid perpetuals | [hyperliquid_perp_feeder](hyperliquid/hyperliquid_perp_feeder/README.md) | Default perpetual DEX: BBO and trades, plus L2 book snapshots at least 500 ms apart. JSON channel/data envelopes; coin names come from `meta`. See app README for official references and limits. | Not verified. |

### Hosting evidence

Reviewed **2026-11-02**. DNS observations are from this development environment's resolver;
traffic steering, failover and endpoint overrides can change the result. They identify the public
serving endpoint, not necessarily the engine that produced the data. No comparative latency test
was performed; measure the actual subscriptions from candidate regions before choosing deployment.

- **Binance Spot and USDⓈ-M:** all eight IPv4 addresses returned for each hostname matched
  `AMAZON`/`EC2` prefixes in `ap-northeast-1` in the
  [AWS address-range file](https://ip-ranges.amazonaws.com/ip-ranges.json)
  (`createDate: 2026-11-02-07-27-05`). Representative addresses were `13.158.66.47` for Spot
  and `35.72.220.177` for USDⓈ-M. AWS identifies that region as
  [Asia Pacific (Tokyo)](https://docs.aws.amazon.com/global-infrastructure/latest/regions/aws-regions.html).
  These are observations, not addresses to hardcode.
- **bitFlyer:** observed chain:
  `ws.lightstream.bitflyer.com` → `lightstream-ws.trafficmanager.net` →
  `horizon-f5-lspejpv4.japaneast.cloudapp.azure.com` (`135.149.75.36`). This supports
  Azure Japan East for the current endpoint; Microsoft lists the region's physical location as
  [Tokyo/Saitama](https://learn.microsoft.com/en-us/azure/reliability/regions-list).
- **Deribit:** its [server infrastructure page](https://support.deribit.com/hc/en-us/articles/25944617582877-Server-Infrastructure)
  explicitly places infrastructure in LD4 and identifies `www.deribit.com` as the load-balanced
  REST/WebSocket entry point. This example does not use colocation or private connectivity.
- **OKX:** [Zenlayer's November 2023 case study](https://zenlayer.medium.com/case-study-okx-cuts-inter-cloud-latency-to-2-ms-with-zenlayer-cloud-networking-3403ad7b5141)
  describes OKX workloads across AWS/Alibaba Cloud and interconnections in Hong Kong and the eastern
  US, with plans spanning Hong Kong, Singapore and Tokyo. It does not locate this specific Spot feed.
  Current DNS returned `ws.okx.com.cdn.cloudflare.net` (`104.18.43.174`, `172.64.144.82`), so it
  does not establish the origin location. Hong Kong remains a deployment candidate, not a confirmed
  current WebSocket origin.

## Symbol providers

The providers fetch an initial catalog over WebSocket or HTTPS and preserve its JSON response
envelope on stdout. WebSocket acknowledgements/status messages do not complete a catalog request;
HTTPS providers require HTTP 200 and the expected success envelope. The new perpetual providers select the documented instrument type when an endpoint mixes products.
Filtered catalogs retain the venue’s envelope and matching instruments’ fields. Several existing providers
return broader catalogs. Each row describes its scope.
The examples below are abbreviated snapshots, not current trading rules. Binance SBE feeds can
use the existing Binance Spot JSON symbol catalog.

| Exchange | App | Example symbols | Symbol information example / catalog scope |
| --- | --- | --- | --- |
| Binance Spot | [binance_spot_symbol_provider](binance/binance_spot_symbol_provider/README.md) | `BTCUSDT`, `ETHUSDT`, `SOLUSDT` | `{"symbol":"BTCUSDT","status":"TRADING","baseAsset":"BTC","quoteAsset":"USDT","baseAssetPrecision":8,"quoteAssetPrecision":8,"filters":[{"filterType":"PRICE_FILTER","minPrice":"0.01","maxPrice":"1000000.00","tickSize":"0.01"},{"filterType":"LOT_SIZE","minQty":"0.00001","maxQty":"9000.00000","stepSize":"0.00001"}]}` |
| Binance USDⓈ-M perpetuals (default: USDT-margined BTCUSDT) | [binance_perp_symbol_provider](binance/binance_perp_symbol_provider/README.md) | `BTCUSDT`, `ETHUSDT`, `SOLUSDT` | HTTPS `GET /fapi/v1/exchangeInfo`. Full USDⓈ-M catalog, including dated/inactive contracts; select `contractType=PERPETUAL` downstream. Example: `{"symbol":"BTCUSDT","contractType":"PERPETUAL","baseAsset":"BTC","quoteAsset":"USDT"}` |
| Coinbase | [coinbase_spot_symbol_provider](coinbase/coinbase_spot_symbol_provider/README.md) | `BTC-USD`, `ETH-USD`, `SOL-USD` | `{"id":"BTC-USD","base_currency":"BTC","quote_currency":"USD","quote_increment":"0.01"}` |
| Coinbase Global Derivatives perpetuals | [coinbase_perp_symbol_provider](coinbase/coinbase_perp_symbol_provider/README.md) | `BTC_USDC-PERPETUAL` | Public JSON-RPC over HTTPS. Selects `settlement_period=perpetual` from the futures catalog. |
| Upbit | [upbit_spot_symbol_provider](upbit/upbit_spot_symbol_provider/README.md) | `SGD-BTC`, `SGD-ETH`, `SGD-SOL` | HTTPS `GET /v1/market/all?is_details=true`. Singapore market codes/names/warnings; not full tick/lot rules. Example: `{"market":"SGD-BTC","english_name":"Bitcoin","market_warning":"NONE"}` |
| OKX Spot | [okx_spot_symbol_provider](okx/okx_spot_symbol_provider/README.md) | `BTC-USDT`, `ETH-USDT`, `SOL-USDT` | HTTPS `GET /api/v5/public/instruments?instType=SPOT`. Spot instrument specifications and state. Example: `{"instId":"BTC-USDT","instType":"SPOT","baseCcy":"BTC","quoteCcy":"USDT"}` |
| OKX perpetual swaps | [okx_perp_symbol_provider](okx/okx_perp_symbol_provider/README.md) | `BTC-USDT-SWAP` | Public V5 HTTPS instruments with `instType=SWAP`. |
| Bybit | [bybit_spot_symbol_provider](bybit/bybit_spot_symbol_provider/README.md) | `BTCUSDT`, `ETHUSDT`, `SOLUSDT` | HTTPS `GET /v5/market/instruments-info?category=spot`. Spot specifications; no Spot pagination. Example: `{"symbol":"BTCUSDT","baseCoin":"BTC","quoteCoin":"USDT","status":"Trading"}` |
| Bybit linear perpetuals | [bybit_perp_symbol_provider](bybit/bybit_perp_symbol_provider/README.md) | `BTCUSDT` | HTTPS V5 linear catalog across all cursor pages, filtered on `contractType=LinearPerpetual`. |
| Bitget | [bitget_spot_symbol_provider](bitget/bitget_spot_symbol_provider/README.md) | `BTCUSDT`, `ETHUSDT`, `SOLUSDT` | HTTPS `GET /api/v3/market/instruments?category=SPOT`. V3 Spot catalog, including tokenized assets. Example: `{"symbol":"BTCUSDT","category":"SPOT","baseCoin":"BTC","quoteCoin":"USDT"}` |
| Bitget USDT perpetuals | [bitget_perp_symbol_provider](bitget/bitget_perp_symbol_provider/README.md) | `BTCUSDT` | HTTPS V3 USDT futures instruments with `type=perpetual`. |
| Gate | [gate_spot_symbol_provider](gate/gate_spot_symbol_provider/README.md) | `BTC_USDT`, `ETH_USDT`, `SOL_USDT` | HTTPS `GET /api/v4/spot/currency_pairs`. Pair specifications, precision and trading status. Example: `{"id":"BTC_USDT","base":"BTC","quote":"USDT","trade_status":"tradable"}` |
| Gate USDT perpetuals | [gate_perp_symbol_provider](gate/gate_perp_symbol_provider/README.md) | `BTC_USDT` | HTTPS USDT-settled perpetual contract specifications. |
| KuCoin | [kucoin_spot_symbol_provider](kucoin/kucoin_spot_symbol_provider/README.md) | `BTC-USDT`, `ETH-USDT`, `SOL-USDT` | HTTPS `GET /api/v2/symbols`. Pair specifications, increments and minimum funds. Example: `{"symbol":"BTC-USDT","baseCurrency":"BTC","quoteCurrency":"USDT","enableTrading":true}` |
| KuCoin perpetual futures | [kucoin_perp_symbol_provider](kucoin/kucoin_perp_symbol_provider/README.md) | `XBTUSDTM` | HTTPS active contracts with perpetual type `FFWCSX`, including those pending delisting. |
| MEXC | [mexc_spot_symbol_provider](mexc/mexc_spot_symbol_provider/README.md) | `BTCUSDT`, `ETHUSDT`, `SOLUSDT` | HTTPS `GET /api/v3/exchangeInfo`. JSON API catalog for the Protobuf market-data feeder. Example: `{"symbol":"BTCUSDT","baseAsset":"BTC","quoteAsset":"USDT","status":"1"}` |
| MEXC perpetual futures | [mexc_perp_symbol_provider](mexc/mexc_perp_symbol_provider/README.md) | `BTC_USDT` | HTTPS contract details with `futureType=1`. |
| HTX | [htx_spot_symbol_provider](htx/htx_spot_symbol_provider/README.md) | `btcusdt`, `ethusdt`, `solusdt` | HTTPS `GET /v2/settings/common/symbols`. Full snapshot (`full=1`); includes offline entries. Example: `{"sc":"btcusdt","bc":"btc","qc":"usdt","state":"online"}` |
| HTX linear perpetual swaps | [htx_perp_symbol_provider](htx/htx_perp_symbol_provider/README.md) | `BTC-USDT` | HTTPS linear-swap contract table with `business_type=swap`. |
| Crypto.com | [crypto_com_spot_symbol_provider](crypto_com/crypto_com_spot_symbol_provider/README.md) | `BTC_USDT`, `ETH_USDT`, `SOL_USDT` | HTTPS `GET /exchange/v1/public/get-instruments`. Mixed product catalog; select `inst_type=CCY_PAIR` downstream. Example: `{"symbol":"BTC_USDT","inst_type":"CCY_PAIR","base_ccy":"BTC","quote_ccy":"USDT"}` |
| Crypto.com perpetual swaps | [crypto_com_perp_symbol_provider](crypto_com/crypto_com_perp_symbol_provider/README.md) | `BTCUSD-PERP` | HTTPS exchange instruments with `inst_type=PERPETUAL_SWAP`. |
| Kraken | [kraken_spot_symbol_provider](kraken/kraken_spot_symbol_provider/README.md) | `BTC/USD`, `ETH/USD`, `SOL/USD` | `{"symbol":"BTC/USD","base":"BTC","quote":"USD","price_increment":0.1,"qty_increment":1e-08}` |
| Kraken perpetual futures | [kraken_perp_symbol_provider](kraken/kraken_perp_symbol_provider/README.md) | `PF_XBTUSD` | Unified WebSocket derivatives instrument snapshot. Selects `PF_` and `PI_` perpetual contracts in `data.pairs`. |
| LBank | [lbank_spot_symbol_provider](lbank/lbank_spot_symbol_provider/README.md) | `btc_usdt`, `eth_usdt`, `sol_usdt` | HTTPS `GET /v2/accuracy.do`. Pair specifications and precision, not just names. Example: `{"symbol":"btc_usdt","priceAccuracy":"2","quantityAccuracy":"5"}` |
| LBank linear perpetuals | [lbank_perp_symbol_provider](lbank/lbank_perp_symbol_provider/README.md) | `BTCUSDT` | Public HTTPS POST with `category=linear`. Reads the instruments in `data.list`. |
| XT.com | [xt_spot_symbol_provider](xt/xt_spot_symbol_provider/README.md) | `btc_usdt`, `eth_usdt`, `sol_usdt` | HTTPS `GET /v4/public/symbol`. Full symbol list with filters; no cached-version suppression. Example: `{"symbol":"btc_usdt","state":"ONLINE","baseCurrency":"btc","quoteCurrency":"usdt"}` |
| XT USDT perpetuals | [xt_perp_symbol_provider](xt/xt_perp_symbol_provider/README.md) | `btc_usdt` | HTTPS USD-margined futures symbols with `contractType=PERPETUAL`. |
| bitFlyer Spot (Japan) | [bitflyer_spot_symbol_provider](bitflyer/bitflyer_spot_symbol_provider/README.md) | `BTC_JPY`, `ETH_JPY`, `XRP_JPY` | HTTPS `GET /v1/markets`. Japan market codes/types; includes FX/CFD. Select `market_type=Spot`; tick/lot rules are not supplied. Example: `{"product_code":"BTC_JPY","market_type":"Spot"}` |
| Deribit perpetuals (default: inverse BTC-PERPETUAL) | [deribit_perp_symbol_provider](deribit/deribit_perp_symbol_provider/README.md) | `BTC-PERPETUAL`, `ETH-PERPETUAL`, `BTC_USDC-PERPETUAL` | `{"instrument_name":"BTC-PERPETUAL","base_currency":"BTC","quote_currency":"USD","settlement_period":"perpetual"}` |
| Deribit spot | [deribit_spot_symbol_provider](deribit/deribit_spot_symbol_provider/README.md) | `BTC_USDT` | WebSocket JSON-RPC `public/get_instruments` for all currencies with `kind=spot` and `expired=false`. |
| Hyperliquid Spot | [hyperliquid_spot_symbol_provider](hyperliquid/hyperliquid_spot_symbol_provider/README.md) | `PURR/USDC`, `@1`, `@2` | `{"name":"PURR/USDC","tokens":[1,0],"index":0}` |
| Hyperliquid perpetuals | [hyperliquid_perp_symbol_provider](hyperliquid/hyperliquid_perp_symbol_provider/README.md) | `BTC`, `ETH`, `SOL` | `{"name":"BTC","szDecimals":5,"maxLeverage":40}` |

All symbol providers accept `--exit-after-sec SECONDS` and handle Ctrl+C/SIGTERM using the shared
`app_terminator`. The timing matches feeders: omitted adds no application limit, positive values
count from connection, and `0` closes before requesting a catalog. Transport deadlines still apply.
Providers return **0** only after catalog output; timeout, cancellation and failure return **1**.
The `asio_comm_provider_exit` local TLS suite checks these rules across HTTPS and WebSocket providers.

### Implementation and validation

On **2026-11-05**, the 13 HTTPS-backed symbol providers were implemented with `nom::https`,
then each fetched its production catalog successfully over **HTTP/1.1**. None remains skipped
for lack of HTTPS or a requirement for HTTP/2. These were single public requests without credentials;
regional access rules and future endpoint changes can still affect deployment.

HTTPS providers request uncompressed JSON and close after publishing the catalog. Bybit linear perpetuals
follow the venue’s pagination cursor. LBank linear perpetuals use a timestamped public POST.
The default response limit is 16 MiB and can be set with `--max-response-size`. For Bybit this also
bounds the combined page bodies. The local TLS fixtures exercise request formatting, product selection,
pagination, response limits, API failures and shutdown.

[common_app_nodes.h](common_app_nodes.h) defines `asio_service`, `app_terminator`,
`service_command` and `feed_event`. The shared terminator reads `exit_after_sec` and
`require_completion` from each app's config. Feeders allow successful intentional stops; providers
require a `completed` event after catalog output for success. Exchange clients, output nodes and
assembly composition remain explicit in each `main.cpp`.

All listed feeders and symbol providers have build targets and individual READMEs. Each app keeps
defaults, argument parsing and `app_config::validate()` in its own `config.h`.
Validation returns `std::expected<void, std::string>` without modifying the configuration. The exchange
client, output node, and assembly/relay wiring remain in `main.cpp`. Connection callbacks,
subscriptions and any heartbeat timers are directly visible in that client node. The HTX feeders
additionally link zlib. These examples do not execute orders.

On **2026-11-02**, the five new symbol providers fetched production catalogs successfully. All 14
new feeders that require no credentials received production data during short subscriptions.
Binance SBE production access remains unverified without an Ed25519 API key; local fixtures cover
its authentication header, template identification and suppression of market payloads.

The `asio_comm_exchange_apps` integration suite checks the new apps with local TLS peers, including
two-symbol subscriptions, acknowledgement exclusion, fragmented messages, application/control
heartbeats, binary log suppression and shutdown. Live checks establish protocol compatibility at
one point in time; they do not establish lossless capture or sequence reconciliation.

## Diagnostics and general examples

- [binance_spot_resubscribe_test](binance/binance_spot_resubscribe_test/README.md): start a Spot subscription,
  then add symbols directly from the Nth market-data callback on the same connection.
- [web_socket_example](web_socket_example/README.md): connect, optionally send a message, print the
  first reply and close; includes client parameter examples.
- [https_example](https_example/README.md): verified TLS, GET responses and request submission from response callbacks.
- [timer_example](timer_example/README.md): one-shot timer rearming and expiry delivery through Assembly/relay.
- [asio_comm_example](asio_comm_example/README.md): configure logging and run a local Assembly/relay workflow.
