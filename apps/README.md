# Example applications

[Project overview and shared build instructions][repo]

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

[Latest saved connectivity test summary][connectivity-summary].

Run [conn_test.sh][conn-test] **from a configured asio_comm build directory**:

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
It requires Bash 4 or newer and GNU `timeout` (also detected as `gtimeout` or `gnutimeout`)
or the built-in macOS `timeout`. Elapsed time comes from Linux `/proc/uptime` when available
and from Python 3's monotonic clock elsewhere.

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
[`nom::timer`][timer] for that policy. Control-Ping monitoring remains a
separate [WebSocket connection policy][websocket-ping].

## Market-data feeders

These public WebSocket examples use Assembly/relay. JSON feeds log raw payloads; binary feeds log
only message type and size. Basic string checks identify API errors and heartbeats. They do not
construct a market-data model, reconstruct order books,
or automatically reconnect. App names link to their build instructions, configuration and workflows;
source comments explain subscription limits and API decisions.

Application heartbeat and subscription-pacing waits use [`nom::timer`][timer].
Cancellation suppresses pending callbacks, including expiries already queued for delivery.

Every feeder accepts `--exit-after-sec SECONDS`: omitted means unlimited, a positive value counts
from the completed WebSocket handshake (independent of received data), and `0` closes immediately
after connection before subscribing. Connection setup retains its separate WebSocket deadline.
Ctrl+C (`SIGINT`) and `SIGTERM` work during setup and streaming. Intentional stops exit **0**;
connection failures and unexpected disconnects exit **1**. Stops cancel owned timers and signal
waits, close the transport, drain callbacks and flush logs; they do not wait for a WebSocket closing
handshake. The `asio_comm_feeder_exit` integration suite checks this contract for all feeders using
local TLS peers.

Feeders use the `app_terminator` Assembly node from [common_app_nodes.h][app-nodes],
before every other stop handler. It owns signals, an optional `nom::timer` and the exit result; clients
relay connection/failure events and own their exchange-specific timers. Relay forwarding starts after
the originating node, so this ordering is required for the stop command to reach every interested node.

Frequencies below describe exchange publication intervals, not guaranteed delivery latency.
Event-driven streams can be silent when nothing changes. Locations concern serving infrastructure,
not company headquarters; see the dated [hosting evidence][hosting-evidence] below.

| Exchange | Feeder app | Data, format and frequency | Possible hosting location |
| --- | --- | --- | --- |
| Binance Spot | [binance_spot_feeder][binance-spot-feeder] | Best bid/ask (`bookTicker`) and individual trades (`trade`), event-driven; incremental depth at **100 ms** by default (`depth@100ms`), or **1000 ms** with `depth`. Raw JSON event objects; depth levels are `[price, quantity]` string pairs. [Stream specification][binance-stream-specification]. | **AWS Tokyo, `ap-northeast-1`**: current `stream.binance.com` DNS addresses map to this region. Endpoint observation, not matching-engine proof. |
| Binance Spot (SBE) | [binance_spot_sbe_feeder][binance-spot-sbe-feeder] | SBE trades and best bid/ask (event-driven), depth changes (20 ms). Logs only template name/ID and byte count; JSON control replies are identified as `JSON:control`. Requires `BINANCE_SBE_API_KEY` (Ed25519). See app README for official references and limits. | Not verified. |
| Binance USDⓈ-M perpetuals (default: USDT-margined BTCUSDT) | [binance_perp_feeder][binance-perp-feeder] | Best bid/ask (`bookTicker`), individual trades (`trade`), and incremental depth at **100 ms** by default; plain `depth` uses the server default. Raw JSON event objects and `[price, quantity]` depth pairs. Book ticker is event-driven; raw trade timing has no published guarantee. [Public stream catalog][binance-public-stream-catalog]. Raw `trade` is an observed, undocumented channel; see the app README's dated verification. | **AWS Tokyo, `ap-northeast-1`**: independently checked `fstream.binance.com` DNS addresses map to this region. Endpoint observation, not matching-engine proof. |
| Coinbase | [coinbase_spot_feeder][coinbase-spot-feeder] | Spot ticker/BBO, individual matches and full-book snapshot then `level2_batch` changes (50 ms). JSON objects; heartbeat every second. See app README for official references and limits. | Not verified. |
| Coinbase Global Derivatives perpetuals | [coinbase_perp_feeder][coinbase-perp-feeder] | ticker, trades, book. Default `BTC_USDC-PERPETUAL`. | Unverified. |
| Upbit | [upbit_spot_feeder][upbit-spot-feeder] | Singapore Spot: ticker, trades and order-book snapshots in full-field JSON, initially and on updates. Uses `SGD-BTC` and the regional endpoint; publication follows channel events. See app README for official references and limits. | Not verified. |
| OKX Spot | [okx_spot_feeder][okx-spot-feeder] | Ticker/BBO at most once per **100 ms** on changes; trades pushed on executions, potentially aggregating matches; **400-level** book snapshot then **100 ms** changes. JSON `arg`/`data` envelope, with `action` for books; levels contain price, size and auxiliary fields. [Tickers][okx-tickers], [trades][okx-trades], [books][okx-books]. | **Hong Kong is a candidate**, supported by historical AWS/Alibaba Cloud infrastructure evidence. Current `ws.okx.com` resolves through Cloudflare; its origin cloud, region and facility are unconfirmed. See evidence below. |
| OKX perpetual swaps | [okx_perp_feeder][okx-perp-feeder] | Swap tickers, trades in contracts, and 400-level book snapshots followed by changes at 100 ms intervals. Defaults to `BTC-USDT-SWAP`. | Same public `ws.okx.com` endpoint as OKX Spot. |
| Bybit | [bybit_spot_feeder][bybit-spot-feeder] | V5 Spot ticker plus level-1 BBO snapshots, public trades and 50-level book snapshot/deltas (20 ms). JSON; separate application ping. See app README for official references and limits. | Not verified. |
| Bybit linear perpetuals | [bybit_perp_feeder][bybit-perp-feeder] | tickers, publicTrade, orderbook.50. Default `BTCUSDT`. | Unverified. |
| Bitget | [bitget_spot_feeder][bitget-spot-feeder] | V3 Spot ticker/BBO (200 ms), public trades (event-driven), full book snapshot then changes (50 ms). JSON `arg`/`data` envelopes. See app README for official references and limits. | Not verified. |
| Bitget USDT perpetuals | [bitget_perp_feeder][bitget-perp-feeder] | ticker, publicTrade, books. Default `BTCUSDT`. | Unverified. |
| Gate | [gate_spot_feeder][gate-spot-feeder] | Spot book ticker (10 ms), trades (event-driven) and 20-level snapshots (100 ms). JSON channel/event/result envelopes. See app README for official references and limits. | Not verified. |
| Gate USDT perpetuals | [gate_perp_feeder][gate-perp-feeder] | futures.book_ticker, futures.trades, futures.order_book_update. Default `BTC_USDT`. | Unverified. |
| KuCoin | [kucoin_spot_feeder][kucoin-spot-feeder] | Public V2 Spot ticker, level-1 BBO and trades (event-driven), 50-level book snapshots (100 ms). JSON `T`/`d` envelopes; current public endpoint needs no Classic bullet token. See app README for official references and limits. | Not verified. |
| KuCoin perpetual futures | [kucoin_perp_feeder][kucoin-perp-feeder] | ticker and obu (level 1), trade, obu (50 levels). Default `XBTUSDTM`. | Unverified. |
| MEXC | [mexc_spot_feeder][mexc-spot-feeder] | Spot aggregated-delivery BBO, deals and depth channels (100 ms), encoded with Protobuf. Logs only wrapper channel/type and message byte count. See app README for official references and limits. | Not verified. |
| MEXC perpetual futures | [mexc_perp_feeder][mexc-perp-feeder] | sub.ticker, sub.deal, sub.depth.full (5 levels). Default `BTC_USDT`. | Unverified. |
| HTX | [htx_spot_feeder][htx-spot-feeder] | Spot BBO/trades and ungrouped book snapshots, gzip-compressed JSON. Logs only channel/type and compressed byte count; inflates to handle heartbeat/error tokens. Requires zlib. See app README for official references and limits. | Not verified. |
| HTX linear perpetual swaps | [htx_perp_feeder][htx-perp-feeder] | bbo, trade.detail, depth.step0. Default `BTC-USDT`. | Unverified. |
| Crypto.com | [crypto_com_spot_feeder][crypto-com-spot-feeder] | Spot ticker/BBO, trades and 50-level book snapshots with incremental updates at 10 ms. One batched subscription and server-initiated application heartbeats. See app README for official references and limits. | Not verified. |
| Crypto.com perpetual swaps | [crypto_com_perp_feeder][crypto-com-perp-feeder] | ticker, trade, book (10 levels). Default `BTCUSD-PERP`. | Unverified. |
| Kraken | [kraken_spot_feeder][kraken-spot-feeder] | V2 Spot BBO-triggered ticker, trades and 100-level book snapshot then updates; event-driven JSON channel/type/data envelopes. See app README for official references and limits. | Not verified. |
| Kraken perpetual futures | [kraken_perp_feeder][kraken-perp-feeder] | ticker, trade, book (100 levels). Default `PF_XBTUSD`. | Unverified. |
| LBank | [lbank_spot_feeder][lbank-spot-feeder] | Spot tick summary, trades and 100-level depth snapshots; JSON objects. Publication intervals are not specified by the linked reference. Echoes application heartbeat tokens. See app README for official references and limits. | Not verified. |
| LBank linear perpetuals | [lbank_perp_feeder][lbank-perp-feeder] | tick, trade, depth (25 levels). Default `BTCUSDT`. | Unverified. |
| XT.com | [xt_spot_feeder][xt-spot-feeder] | Spot ticker (1 s), individual trades (event-driven), 20-level depth snapshots (1 s). JSON topic/event/data envelopes and text ping/pong. See app README for official references and limits. | Not verified. |
| XT USDT perpetuals | [xt_perp_feeder][xt-perp-feeder] | agg_ticker, trade, depth_update (100 ms). Default `btc_usdt`. | Unverified. |
| bitFlyer Spot (Japan) | [bitflyer_spot_feeder][bitflyer-spot-feeder] | Ticker/BBO, executions, board snapshots and changes. JSON-RPC `channelMessage`, with an object or execution array in `params.message`. Executions and board changes are event-driven; ticker/snapshot publication is throttled without a documented fixed interval. [Ticker][ticker], [executions][executions], [board changes][board-changes], [snapshots][snapshots]. | **Azure Japan East (`japaneast`), Tokyo/Saitama**: observed WebSocket DNS chain names that region. Exact facility and matching-engine location are unverified. |
| Deribit perpetuals (default: inverse BTC-PERPETUAL) | [deribit_perp_feeder][deribit-perp-feeder] | Ticker/BBO and contract statistics, trade arrays, full-depth book snapshot then changes. JSON-RPC `subscription` notifications in `params.data`; book entries are `[action, price, amount]`. All selected channels use **100 ms** aggregation. [Ticker][deribit-ticker], [trades][deribit-trades], [book][deribit-book]. | **Equinix LD4, Slough, UK**: [exchange-confirmed infrastructure][deribit-infrastructure]. The example uses the public, load-balanced `www.deribit.com` endpoint. |
| Deribit spot | [deribit_spot_feeder][deribit-spot-feeder] | ticker, trades, book. Default `BTC_USDT`. | Unverified. |
| Hyperliquid Spot | [hyperliquid_spot_feeder][hyperliquid-spot-feeder] | BBO and trades, plus L2 book snapshots at least 500 ms apart. JSON channel/data envelopes; spot pair indexes come from `spotMeta`. See app README for official references and limits. | Not verified. |
| Hyperliquid perpetuals | [hyperliquid_perp_feeder][hyperliquid-perp-feeder] | Default perpetual DEX: BBO and trades, plus L2 book snapshots at least 500 ms apart. JSON channel/data envelopes; coin names come from `meta`. See app README for official references and limits. | Not verified. |

### Hosting evidence

Reviewed **2026-11-02**. DNS observations are from this development environment's resolver;
traffic steering, failover and endpoint overrides can change the result. They identify the public
serving endpoint, not necessarily the engine that produced the data. No comparative latency test
was performed; measure the actual subscriptions from candidate regions before choosing deployment.

- **Binance Spot and USDⓈ-M:** all eight IPv4 addresses returned for each hostname matched
  `AMAZON`/`EC2` prefixes in `ap-northeast-1` in the
  [AWS address-range file][aws-address-range-file]
  (`createDate: 2026-11-02-07-27-05`). Representative addresses were `13.158.66.47` for Spot
  and `35.72.220.177` for USDⓈ-M. AWS identifies that region as
  [Asia Pacific (Tokyo)][asia-pacific-tokyo].
  These are observations, not addresses to hardcode.
- **bitFlyer:** observed chain:
  `ws.lightstream.bitflyer.com` → `lightstream-ws.trafficmanager.net` →
  `horizon-f5-lspejpv4.japaneast.cloudapp.azure.com` (`135.149.75.36`). This supports
  Azure Japan East for the current endpoint; Microsoft lists the region's physical location as
  [Tokyo/Saitama][tokyo-saitama].
- **Deribit:** its [server infrastructure page][deribit-infrastructure]
  explicitly places infrastructure in LD4 and identifies `www.deribit.com` as the load-balanced
  REST/WebSocket entry point. This example does not use colocation or private connectivity.
- **OKX:** [Zenlayer's November 2023 case study][zenlayer]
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
| Binance Spot | [binance_spot_symbol_provider][binance-spot-provider] | `BTCUSDT`, `ETHUSDT`, `SOLUSDT` | `{"symbol":"BTCUSDT","status":"TRADING","baseAsset":"BTC","quoteAsset":"USDT","baseAssetPrecision":8,"quoteAssetPrecision":8,"filters":[{"filterType":"PRICE_FILTER","minPrice":"0.01","maxPrice":"1000000.00","tickSize":"0.01"},{"filterType":"LOT_SIZE","minQty":"0.00001","maxQty":"9000.00000","stepSize":"0.00001"}]}` |
| Binance USDⓈ-M perpetuals (default: USDT-margined BTCUSDT) | [binance_perp_symbol_provider][binance-perp-provider] | `BTCUSDT`, `ETHUSDT`, `SOLUSDT` | HTTPS `GET /fapi/v1/exchangeInfo`. Full USDⓈ-M catalog, including dated/inactive contracts; select `contractType=PERPETUAL` downstream. Example: `{"symbol":"BTCUSDT","contractType":"PERPETUAL","baseAsset":"BTC","quoteAsset":"USDT"}` |
| Coinbase | [coinbase_spot_symbol_provider][coinbase-spot-provider] | `BTC-USD`, `ETH-USD`, `SOL-USD` | `{"id":"BTC-USD","base_currency":"BTC","quote_currency":"USD","quote_increment":"0.01"}` |
| Coinbase Global Derivatives perpetuals | [coinbase_perp_symbol_provider][coinbase-perp-provider] | `BTC_USDC-PERPETUAL` | Public JSON-RPC over HTTPS. Selects `settlement_period=perpetual` from the futures catalog. |
| Upbit | [upbit_spot_symbol_provider][upbit-spot-provider] | `SGD-BTC`, `SGD-ETH`, `SGD-SOL` | HTTPS `GET /v1/market/all?is_details=true`. Singapore market codes/names/warnings; not full tick/lot rules. Example: `{"market":"SGD-BTC","english_name":"Bitcoin","market_warning":"NONE"}` |
| OKX Spot | [okx_spot_symbol_provider][okx-spot-provider] | `BTC-USDT`, `ETH-USDT`, `SOL-USDT` | HTTPS `GET /api/v5/public/instruments?instType=SPOT`. Spot instrument specifications and state. Example: `{"instId":"BTC-USDT","instType":"SPOT","baseCcy":"BTC","quoteCcy":"USDT"}` |
| OKX perpetual swaps | [okx_perp_symbol_provider][okx-perp-provider] | `BTC-USDT-SWAP` | Public V5 HTTPS instruments with `instType=SWAP`. |
| Bybit | [bybit_spot_symbol_provider][bybit-spot-provider] | `BTCUSDT`, `ETHUSDT`, `SOLUSDT` | HTTPS `GET /v5/market/instruments-info?category=spot`. Spot specifications; no Spot pagination. Example: `{"symbol":"BTCUSDT","baseCoin":"BTC","quoteCoin":"USDT","status":"Trading"}` |
| Bybit linear perpetuals | [bybit_perp_symbol_provider][bybit-perp-provider] | `BTCUSDT` | HTTPS V5 linear catalog across all cursor pages, filtered on `contractType=LinearPerpetual`. |
| Bitget | [bitget_spot_symbol_provider][bitget-spot-provider] | `BTCUSDT`, `ETHUSDT`, `SOLUSDT` | HTTPS `GET /api/v3/market/instruments?category=SPOT`. V3 Spot catalog, including tokenized assets. Example: `{"symbol":"BTCUSDT","category":"SPOT","baseCoin":"BTC","quoteCoin":"USDT"}` |
| Bitget USDT perpetuals | [bitget_perp_symbol_provider][bitget-perp-provider] | `BTCUSDT` | HTTPS V3 USDT futures instruments with `type=perpetual`. |
| Gate | [gate_spot_symbol_provider][gate-spot-provider] | `BTC_USDT`, `ETH_USDT`, `SOL_USDT` | HTTPS `GET /api/v4/spot/currency_pairs`. Pair specifications, precision and trading status. Example: `{"id":"BTC_USDT","base":"BTC","quote":"USDT","trade_status":"tradable"}` |
| Gate USDT perpetuals | [gate_perp_symbol_provider][gate-perp-provider] | `BTC_USDT` | HTTPS USDT-settled perpetual contract specifications. |
| KuCoin | [kucoin_spot_symbol_provider][kucoin-spot-provider] | `BTC-USDT`, `ETH-USDT`, `SOL-USDT` | HTTPS `GET /api/v2/symbols`. Pair specifications, increments and minimum funds. Example: `{"symbol":"BTC-USDT","baseCurrency":"BTC","quoteCurrency":"USDT","enableTrading":true}` |
| KuCoin perpetual futures | [kucoin_perp_symbol_provider][kucoin-perp-provider] | `XBTUSDTM` | HTTPS active contracts with perpetual type `FFWCSX`, including those pending delisting. |
| MEXC | [mexc_spot_symbol_provider][mexc-spot-provider] | `BTCUSDT`, `ETHUSDT`, `SOLUSDT` | HTTPS `GET /api/v3/exchangeInfo`. JSON API catalog for the Protobuf market-data feeder. Example: `{"symbol":"BTCUSDT","baseAsset":"BTC","quoteAsset":"USDT","status":"1"}` |
| MEXC perpetual futures | [mexc_perp_symbol_provider][mexc-perp-provider] | `BTC_USDT` | HTTPS contract details with `futureType=1`. |
| HTX | [htx_spot_symbol_provider][htx-spot-provider] | `btcusdt`, `ethusdt`, `solusdt` | HTTPS `GET /v2/settings/common/symbols`. Full snapshot (`full=1`); includes offline entries. Example: `{"sc":"btcusdt","bc":"btc","qc":"usdt","state":"online"}` |
| HTX linear perpetual swaps | [htx_perp_symbol_provider][htx-perp-provider] | `BTC-USDT` | HTTPS linear-swap contract table with `business_type=swap`. |
| Crypto.com | [crypto_com_spot_symbol_provider][crypto-com-spot-provider] | `BTC_USDT`, `ETH_USDT`, `SOL_USDT` | HTTPS `GET /exchange/v1/public/get-instruments`. Mixed product catalog; select `inst_type=CCY_PAIR` downstream. Example: `{"symbol":"BTC_USDT","inst_type":"CCY_PAIR","base_ccy":"BTC","quote_ccy":"USDT"}` |
| Crypto.com perpetual swaps | [crypto_com_perp_symbol_provider][crypto-com-perp-provider] | `BTCUSD-PERP` | HTTPS exchange instruments with `inst_type=PERPETUAL_SWAP`. |
| Kraken | [kraken_spot_symbol_provider][kraken-spot-provider] | `BTC/USD`, `ETH/USD`, `SOL/USD` | `{"symbol":"BTC/USD","base":"BTC","quote":"USD","price_increment":0.1,"qty_increment":1e-08}` |
| Kraken perpetual futures | [kraken_perp_symbol_provider][kraken-perp-provider] | `PF_XBTUSD` | Unified WebSocket derivatives instrument snapshot. Selects `PF_` and `PI_` perpetual contracts in `data.pairs`. |
| LBank | [lbank_spot_symbol_provider][lbank-spot-provider] | `btc_usdt`, `eth_usdt`, `sol_usdt` | HTTPS `GET /v2/accuracy.do`. Pair specifications and precision, not just names. Example: `{"symbol":"btc_usdt","priceAccuracy":"2","quantityAccuracy":"5"}` |
| LBank linear perpetuals | [lbank_perp_symbol_provider][lbank-perp-provider] | `BTCUSDT` | Public HTTPS POST with `category=linear`. Reads the instruments in `data.list`. |
| XT.com | [xt_spot_symbol_provider][xt-spot-provider] | `btc_usdt`, `eth_usdt`, `sol_usdt` | HTTPS `GET /v4/public/symbol`. Full symbol list with filters; no cached-version suppression. Example: `{"symbol":"btc_usdt","state":"ONLINE","baseCurrency":"btc","quoteCurrency":"usdt"}` |
| XT USDT perpetuals | [xt_perp_symbol_provider][xt-perp-provider] | `btc_usdt` | HTTPS USD-margined futures symbols with `contractType=PERPETUAL`. |
| bitFlyer Spot (Japan) | [bitflyer_spot_symbol_provider][bitflyer-spot-provider] | `BTC_JPY`, `ETH_JPY`, `XRP_JPY` | HTTPS `GET /v1/markets`. Japan market codes/types; includes FX/CFD. Select `market_type=Spot`; tick/lot rules are not supplied. Example: `{"product_code":"BTC_JPY","market_type":"Spot"}` |
| Deribit perpetuals (default: inverse BTC-PERPETUAL) | [deribit_perp_symbol_provider][deribit-perp-provider] | `BTC-PERPETUAL`, `ETH-PERPETUAL`, `BTC_USDC-PERPETUAL` | `{"instrument_name":"BTC-PERPETUAL","base_currency":"BTC","quote_currency":"USD","settlement_period":"perpetual"}` |
| Deribit spot | [deribit_spot_symbol_provider][deribit-spot-provider] | `BTC_USDT` | WebSocket JSON-RPC `public/get_instruments` for all currencies with `kind=spot` and `expired=false`. |
| Hyperliquid Spot | [hyperliquid_spot_symbol_provider][hyperliquid-spot-provider] | `PURR/USDC`, `@1`, `@2` | `{"name":"PURR/USDC","tokens":[1,0],"index":0}` |
| Hyperliquid perpetuals | [hyperliquid_perp_symbol_provider][hyperliquid-perp-provider] | `BTC`, `ETH`, `SOL` | `{"name":"BTC","szDecimals":5,"maxLeverage":40}` |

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

[common_app_nodes.h][app-nodes] defines `asio_service`, `app_terminator`,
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

- [binance_spot_resubscribe_test][binance-spot-resubscribe-test]: start a Spot subscription,
  then add symbols directly from the Nth market-data callback on the same connection.
- [web_socket_example][web-socket-example]: connect, optionally send a message, print the
  first reply and close; includes client parameter examples.
- [https_example][https-example]: verified TLS, GET responses and request submission from response callbacks.
- [timer_example][timer-example]: one-shot timer rearming and expiry delivery through Assembly/relay.
- [asio_comm_example][asio-comm-example]: configure logging and run a local Assembly/relay workflow.

[repo]: ../README.md
[connectivity-summary]: conn_test_summary.md
[conn-test]: ../tools/asio_comm/conn_test.sh
[timer]: ../docs/asio_comm/timer.md
[websocket-ping]: ../docs/asio_comm/web_socket_ping.md
[app-nodes]: common_app_nodes.h
[hosting-evidence]: #hosting-evidence
[binance-spot-feeder]: binance/binance_spot_feeder/README.md
[binance-stream-specification]: https://github.com/binance/binance-spot-api-docs/blob/master/web-socket-streams.md
[binance-spot-sbe-feeder]: binance/binance_spot_sbe_feeder/README.md
[binance-perp-feeder]: binance/binance_perp_feeder/README.md
[binance-public-stream-catalog]: https://developers.binance.com/en/docs/catalog/core-trading-derivatives-trading-usd-s-m-futures/api/ws-streams/public
[coinbase-spot-feeder]: coinbase/coinbase_spot_feeder/README.md
[coinbase-perp-feeder]: coinbase/coinbase_perp_feeder/README.md
[upbit-spot-feeder]: upbit/upbit_spot_feeder/README.md
[okx-spot-feeder]: okx/okx_spot_feeder/README.md
[okx-tickers]: https://www.okx.com/docs-v5/en/#order-book-trading-market-data-ws-tickers-channel
[okx-trades]: https://www.okx.com/docs-v5/en/#order-book-trading-market-data-ws-trades-channel
[okx-books]: https://www.okx.com/docs-v5/en/#order-book-trading-market-data-ws-order-book-channel
[okx-perp-feeder]: okx/okx_perp_feeder/README.md
[bybit-spot-feeder]: bybit/bybit_spot_feeder/README.md
[bybit-perp-feeder]: bybit/bybit_perp_feeder/README.md
[bitget-spot-feeder]: bitget/bitget_spot_feeder/README.md
[bitget-perp-feeder]: bitget/bitget_perp_feeder/README.md
[gate-spot-feeder]: gate/gate_spot_feeder/README.md
[gate-perp-feeder]: gate/gate_perp_feeder/README.md
[kucoin-spot-feeder]: kucoin/kucoin_spot_feeder/README.md
[kucoin-perp-feeder]: kucoin/kucoin_perp_feeder/README.md
[mexc-spot-feeder]: mexc/mexc_spot_feeder/README.md
[mexc-perp-feeder]: mexc/mexc_perp_feeder/README.md
[htx-spot-feeder]: htx/htx_spot_feeder/README.md
[htx-perp-feeder]: htx/htx_perp_feeder/README.md
[crypto-com-spot-feeder]: crypto_com/crypto_com_spot_feeder/README.md
[crypto-com-perp-feeder]: crypto_com/crypto_com_perp_feeder/README.md
[kraken-spot-feeder]: kraken/kraken_spot_feeder/README.md
[kraken-perp-feeder]: kraken/kraken_perp_feeder/README.md
[lbank-spot-feeder]: lbank/lbank_spot_feeder/README.md
[lbank-perp-feeder]: lbank/lbank_perp_feeder/README.md
[xt-spot-feeder]: xt/xt_spot_feeder/README.md
[xt-perp-feeder]: xt/xt_perp_feeder/README.md
[bitflyer-spot-feeder]: bitflyer/bitflyer_spot_feeder/README.md
[ticker]: https://bf-lightning-api.readme.io/docs/realtime-ticker
[executions]: https://bf-lightning-api.readme.io/docs/realtime-executions
[board-changes]: https://bf-lightning-api.readme.io/docs/realtime-board
[snapshots]: https://bf-lightning-api.readme.io/docs/realtime-board-snapshot
[deribit-perp-feeder]: deribit/deribit_perp_feeder/README.md
[deribit-ticker]: https://docs.deribit.com/subscriptions/market-data/tickerinstrument_nameinterval
[deribit-trades]: https://docs.deribit.com/subscriptions/trades/tradesinstrument_nameinterval
[deribit-book]: https://docs.deribit.com/subscriptions/orderbook/bookinstrument_nameinterval
[deribit-infrastructure]: https://support.deribit.com/hc/en-us/articles/25944617582877-Server-Infrastructure
[deribit-spot-feeder]: deribit/deribit_spot_feeder/README.md
[hyperliquid-spot-feeder]: hyperliquid/hyperliquid_spot_feeder/README.md
[hyperliquid-perp-feeder]: hyperliquid/hyperliquid_perp_feeder/README.md
[aws-address-range-file]: https://ip-ranges.amazonaws.com/ip-ranges.json
[asia-pacific-tokyo]: https://docs.aws.amazon.com/global-infrastructure/latest/regions/aws-regions.html
[tokyo-saitama]: https://learn.microsoft.com/en-us/azure/reliability/regions-list
[zenlayer]: https://zenlayer.medium.com/case-study-okx-cuts-inter-cloud-latency-to-2-ms-with-zenlayer-cloud-networking-3403ad7b5141
[binance-spot-provider]: binance/binance_spot_symbol_provider/README.md
[binance-perp-provider]: binance/binance_perp_symbol_provider/README.md
[coinbase-spot-provider]: coinbase/coinbase_spot_symbol_provider/README.md
[coinbase-perp-provider]: coinbase/coinbase_perp_symbol_provider/README.md
[upbit-spot-provider]: upbit/upbit_spot_symbol_provider/README.md
[okx-spot-provider]: okx/okx_spot_symbol_provider/README.md
[okx-perp-provider]: okx/okx_perp_symbol_provider/README.md
[bybit-spot-provider]: bybit/bybit_spot_symbol_provider/README.md
[bybit-perp-provider]: bybit/bybit_perp_symbol_provider/README.md
[bitget-spot-provider]: bitget/bitget_spot_symbol_provider/README.md
[bitget-perp-provider]: bitget/bitget_perp_symbol_provider/README.md
[gate-spot-provider]: gate/gate_spot_symbol_provider/README.md
[gate-perp-provider]: gate/gate_perp_symbol_provider/README.md
[kucoin-spot-provider]: kucoin/kucoin_spot_symbol_provider/README.md
[kucoin-perp-provider]: kucoin/kucoin_perp_symbol_provider/README.md
[mexc-spot-provider]: mexc/mexc_spot_symbol_provider/README.md
[mexc-perp-provider]: mexc/mexc_perp_symbol_provider/README.md
[htx-spot-provider]: htx/htx_spot_symbol_provider/README.md
[htx-perp-provider]: htx/htx_perp_symbol_provider/README.md
[crypto-com-spot-provider]: crypto_com/crypto_com_spot_symbol_provider/README.md
[crypto-com-perp-provider]: crypto_com/crypto_com_perp_symbol_provider/README.md
[kraken-spot-provider]: kraken/kraken_spot_symbol_provider/README.md
[kraken-perp-provider]: kraken/kraken_perp_symbol_provider/README.md
[lbank-spot-provider]: lbank/lbank_spot_symbol_provider/README.md
[lbank-perp-provider]: lbank/lbank_perp_symbol_provider/README.md
[xt-spot-provider]: xt/xt_spot_symbol_provider/README.md
[xt-perp-provider]: xt/xt_perp_symbol_provider/README.md
[bitflyer-spot-provider]: bitflyer/bitflyer_spot_symbol_provider/README.md
[deribit-perp-provider]: deribit/deribit_perp_symbol_provider/README.md
[deribit-spot-provider]: deribit/deribit_spot_symbol_provider/README.md
[hyperliquid-spot-provider]: hyperliquid/hyperliquid_spot_symbol_provider/README.md
[hyperliquid-perp-provider]: hyperliquid/hyperliquid_perp_symbol_provider/README.md
[binance-spot-resubscribe-test]: binance/binance_spot_resubscribe_test/README.md
[web-socket-example]: web_socket_example/README.md
[https-example]: https_example/README.md
[timer-example]: timer_example/README.md
[asio-comm-example]: asio_comm_example/README.md
