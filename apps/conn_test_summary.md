# Connectivity validation

**63 passed, 1 failed, 0 without data, 0 timed out, 1 skipped.** All 32 catalogs contained
the corresponding feeder’s default symbol. The full run received market data from 31 of 32 markets across 17 venues.
Crypto.com declined the perpetual feeder’s WebSocket handshake. A separate retry received
52 market-data messages. Binance Spot SBE was skipped because it requires an API key.

The run started at 03:15:14 and ended at 03:23:41 Singapore time on 10 December 2026
(2026-12-09T19:15:14Z to 2026-12-09T19:23:41Z). Elapsed time was 506.57 seconds.
Both the feeder and provider targets built successfully. From `build/connectivity`, the command was

```sh
env -u BINANCE_SBE_API_KEY ../../tools/asio_comm/conn_test.sh --build \
    --feeder-sec 5 --provider-sec 20 --delay-sec 5 --timeout-sec 40
```

The raw per-application logs, build log and runner summary are available locally under
`build/connectivity/conn_test_results/20261209T191514Z-2jcI0z/`.

## Market coverage

Each row covers one entry in `NOM_MARKET_EXCHANGE_LIST`. Catalog counts include all listed instruments of that
type, regardless of trading status. For mixed catalogs, the second number is the total returned by the provider.
Market-data messages count snapshots and updates for the default symbol during the five-second sample,
excluding acknowledgements and heartbeats. The last column lists the channels that delivered those messages.

| Market | Default symbol | Catalog instruments | Market-data messages | Observed wire channels |
| --- | --- | ---: | ---: | --- |
| `binance_perp` | `BTCUSDT` | 961 of 965 | 12,861 | `bookTicker`, `depth@100ms`, `trade` |
| `binance_spot` | `BTCUSDT` | 3,726 | 4,106 | `bookTicker`, `depth@100ms`, `trade` |
| `bitflyer_spot` | `BTC_JPY` | 8 of 9 | 47 | `lightning_board`, `lightning_board_snapshot`, `lightning_ticker` |
| `bitget_perp` | `BTCUSDT` | 926 | 396 | `books`, `publicTrade`, `ticker` |
| `bitget_spot` | `BTCUSDT` | 3,655 | 153 | `books`, `publicTrade`, `ticker` |
| `bybit_perp` | `BTCUSDT` | 916 | 632 | `orderbook.50`, `publicTrade`, `tickers` |
| `bybit_spot` | `BTCUSDT` | 491 | 656 | `orderbook.1`, `orderbook.50`, `publicTrade`, `tickers` |
| `coinbase_perp` | `BTC_USDC-PERPETUAL` | 153 | 41 | `book`, `ticker`, `trades` |
| `coinbase_spot` | `BTC-USD` | 498 | 626 | `level2_batch`, `matches`, `ticker` |
| `crypto_com_perp` | `BTCUSD-PERP` | 410 | 0 | — |
| `crypto_com_spot` | `BTC_USDT` | 533 of 953 | 45 | `book`, `ticker`, `trade` |
| `deribit_perp` | `BTC-PERPETUAL` | 153 of 222 | 45 | `book`, `ticker`, `trades` |
| `deribit_spot` | `BTC_USDT` | 57 | 29 | `book`, `ticker` |
| `gate_perp` | `BTC_USDT` | 1,040 | 681 | `futures.book_ticker`, `futures.order_book_update`, `futures.trades` |
| `gate_spot` | `BTC_USDT` | 2,116 | 220 | `spot.book_ticker`, `spot.order_book`, `spot.trades` |
| `htx_perp` | `BTC-USDT` | 450 | 1,564 | `bbo`, `depth.step0`, `trade.detail` |
| `htx_spot` | `btcusdt` | 2,212 | 236 | `bbo`, `depth.step0`, `trade.detail` |
| `hyperliquid_perp` | `BTC` | 235 | 76 | `bbo`, `l2Book`, `trades` |
| `hyperliquid_spot` | `@107` | 361 | 34 | `bbo`, `l2Book`, `trades` |
| `kraken_perp` | `PF_XBTUSD` | 195 | 9,009 | `book`, `ticker`, `trade` |
| `kraken_spot` | `BTC/USD` | 1,438 | 2,312 | `book`, `ticker`, `trade` |
| `kucoin_perp` | `XBTUSDTM` | 734 | 1,757 | `obu`, `ticker`, `trade` |
| `kucoin_spot` | `BTC-USDT` | 965 | 1,239 | `obu`, `ticker`, `trade` |
| `lbank_perp` | `BTCUSDT` | 1,652 | 105 | `depth`, `tick`, `trade` |
| `lbank_spot` | `btc_usdt` | 1,333 | 53 | `depth`, `tick`, `trade` |
| `mexc_perp` | `BTC_USDT` | 1,183 | 33 | `push.deal`, `push.depth.full`, `push.ticker` |
| `mexc_spot` | `BTCUSDT` | 1,604 | 97 | `spot@public.aggre.bookTicker.v3.api.pb@100ms`, `spot@public.aggre.deals.v3.api.pb@100ms`, `spot@public.aggre.depth.v3.api.pb@100ms` |
| `okx_perp` | `BTC-USDT-SWAP` | 560 | 692 | `books`, `tickers`, `trades` |
| `okx_spot` | `BTC-USDT` | 1,259 | 96 | `books`, `tickers`, `trades` |
| `upbit_spot` | `SGD-BTC` | 13 | 15 | `orderbook`, `ticker`, `trade` |
| `xt_perp` | `btc_usdt` | 1,229 | 47 | `agg_ticker`, `depth_update`, `trade` |
| `xt_spot` | `btc_usdt` | 1,055 | 14 | `depth`, `ticker`, `trade` |

The Binance perpetual count includes 705 `PERPETUAL` and 256 `TRADIFI_PERPETUAL` instruments.
A separate Bybit request with a page size of 750 returned the same 916 distinct linear perpetuals.
KuCoin’s catalog included 2 open perpetuals with scheduled delistings.

## Application results

The runner counts all relayed feeder payloads, including subscription acknowledgements and application
heartbeats. HTX reports compressed gzip bytes. The XT perpetual feeder reports bytes after WebSocket decompression.
Provider bytes measure the catalog written to stdout. Elapsed times include connection setup.

| Application | Result | Exit | Elapsed (s) | Messages | Payload bytes | Details |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| binance_perp_feeder | PASS | 0 | 5.260 | 12862 | 2502412 | Connected and received application payload |
| binance_perp_symbol_provider | PASS | 0 | 0.140 | 1 | 1200441 | Catalog written successfully |
| binance_spot_feeder | PASS | 0 | 5.240 | 4107 | 610568 | Connected and received application payload |
| binance_spot_sbe_feeder | SKIP | — | 0.000 | — | — | BINANCE_SBE_API_KEY is not set |
| binance_spot_symbol_provider | PASS | 0 | 6.630 | 1 | 7048187 | Catalog written successfully |
| bitflyer_spot_feeder | PASS | 0 | 5.250 | 51 | 33862 | Connected and received application payload |
| bitflyer_spot_symbol_provider | PASS | 0 | 0.150 | 1 | 435 | Catalog written successfully |
| bitget_perp_feeder | PASS | 0 | 5.270 | 399 | 504112 | Connected and received application payload |
| bitget_perp_symbol_provider | PASS | 0 | 0.680 | 1 | 844157 | Catalog written successfully |
| bitget_spot_feeder | PASS | 0 | 5.500 | 156 | 167088 | Connected and received application payload |
| bitget_spot_symbol_provider | PASS | 0 | 0.420 | 1 | 2119905 | Catalog written successfully |
| bybit_perp_feeder | PASS | 0 | 5.250 | 633 | 408704 | Connected and received application payload |
| bybit_perp_symbol_provider | PASS | 0 | 0.250 | 1 | 859677 | Catalog written successfully |
| bybit_spot_feeder | PASS | 0 | 5.250 | 657 | 200945 | Connected and received application payload |
| bybit_spot_symbol_provider | PASS | 0 | 0.070 | 1 | 266371 | Catalog written successfully |
| coinbase_perp_feeder | PASS | 0 | 5.530 | 42 | 92112 | Connected and received application payload |
| coinbase_perp_symbol_provider | PASS | 0 | 0.320 | 1 | 139344 | Catalog written successfully |
| coinbase_spot_feeder | PASS | 0 | 6.030 | 632 | 1347906 | Connected and received application payload |
| coinbase_spot_symbol_provider | PASS | 0 | 2.550 | 1 | 744712 | Catalog written successfully |
| crypto_com_perp_feeder | FAIL | 1 | 0.400 | 0 | 0 | 2026-12-09 19:17:45.366789Z ERROR    web_socket.cpp:503 WS[wss://stream.crypto.com:443/exchange/v1/market:0] Connect/Handshake error: The WebSocket handshake was declined by the remote peer |
| crypto_com_perp_symbol_provider | PASS | 0 | 0.750 | 1 | 179676 | Catalog written successfully |
| crypto_com_spot_feeder | PASS | 0 | 5.290 | 46 | 24076 | Connected and received application payload |
| crypto_com_spot_symbol_provider | PASS | 0 | 0.480 | 1 | 531296 | Catalog written successfully |
| deribit_perp_feeder | PASS | 0 | 5.520 | 46 | 100784 | Connected and received application payload |
| deribit_perp_symbol_provider | PASS | 0 | 1.280 | 1 | 201377 | Catalog written successfully |
| deribit_spot_feeder | PASS | 0 | 5.520 | 30 | 16133 | Connected and received application payload |
| deribit_spot_symbol_provider | PASS | 0 | 0.940 | 1 | 39075 | Catalog written successfully |
| gate_perp_feeder | PASS | 0 | 5.310 | 684 | 197349 | Connected and received application payload |
| gate_perp_symbol_provider | PASS | 0 | 0.920 | 1 | 1341073 | Catalog written successfully |
| gate_spot_feeder | PASS | 0 | 5.340 | 223 | 88973 | Connected and received application payload |
| gate_spot_symbol_provider | PASS | 0 | 0.910 | 1 | 1083210 | Catalog written successfully |
| htx_perp_feeder | PASS | 0 | 5.120 | 1567 | 295808 | Connected and received application payload |
| htx_perp_symbol_provider | PASS | 0 | 0.540 | 1 | 219641 | Catalog written successfully |
| htx_spot_feeder | PASS | 0 | 5.250 | 239 | 49550 | Connected and received application payload |
| htx_spot_symbol_provider | PASS | 0 | 0.130 | 1 | 1026723 | Catalog written successfully |
| hyperliquid_perp_feeder | PASS | 0 | 5.180 | 79 | 36793 | Connected and received application payload |
| hyperliquid_perp_symbol_provider | PASS | 0 | 0.330 | 1 | 17786 | Catalog written successfully |
| hyperliquid_spot_feeder | PASS | 0 | 5.180 | 37 | 18245 | Connected and received application payload |
| hyperliquid_spot_symbol_provider | PASS | 0 | 0.470 | 1 | 145963 | Catalog written successfully |
| kraken_perp_feeder | PASS | 0 | 5.460 | 9017 | 1701939 | Connected and received application payload |
| kraken_perp_symbol_provider | PASS | 0 | 0.580 | 1 | 183156 | Catalog written successfully |
| kraken_spot_feeder | PASS | 0 | 5.330 | 2321 | 524740 | Connected and received application payload |
| kraken_spot_symbol_provider | PASS | 0 | 0.700 | 1 | 571912 | Catalog written successfully |
| kucoin_perp_feeder | PASS | 0 | 5.560 | 1762 | 418340 | Connected and received application payload |
| kucoin_perp_symbol_provider | PASS | 0 | 0.540 | 1 | 1529542 | Catalog written successfully |
| kucoin_spot_feeder | PASS | 0 | 5.430 | 1244 | 353943 | Connected and received application payload |
| kucoin_spot_symbol_provider | PASS | 0 | 0.210 | 1 | 690451 | Catalog written successfully |
| lbank_perp_feeder | PASS | 0 | 5.350 | 108 | 82040 | Connected and received application payload |
| lbank_perp_symbol_provider | PASS | 0 | 0.340 | 1 | 895155 | Catalog written successfully |
| lbank_spot_feeder | PASS | 0 | 5.610 | 53 | 44020 | Connected and received application payload |
| lbank_spot_symbol_provider | PASS | 0 | 1.390 | 1 | 143304 | Catalog written successfully |
| mexc_perp_feeder | PASS | 0 | 5.370 | 36 | 9358 | Connected and received application payload |
| mexc_perp_symbol_provider | PASS | 0 | 0.790 | 1 | 2305769 | Catalog written successfully |
| mexc_spot_feeder | PASS | 0 | 5.340 | 98 | 127256 | Connected and received application payload |
| mexc_spot_symbol_provider | PASS | 0 | 0.070 | 1 | 1317173 | Catalog written successfully |
| okx_perp_feeder | PASS | 0 | 5.300 | 695 | 444983 | Connected and received application payload |
| okx_perp_symbol_provider | PASS | 0 | 0.340 | 1 | 602649 | Catalog written successfully |
| okx_spot_feeder | PASS | 0 | 5.280 | 99 | 158497 | Connected and received application payload |
| okx_spot_symbol_provider | PASS | 0 | 0.370 | 1 | 1364978 | Catalog written successfully |
| upbit_spot_feeder | PASS | 0 | 5.080 | 15 | 34772 | Connected and received application payload |
| upbit_spot_symbol_provider | PASS | 0 | 0.180 | 1 | 926 | Catalog written successfully |
| xt_perp_feeder | PASS | 0 | 5.250 | 48 | 41806 | Connected and received application payload |
| xt_perp_symbol_provider | PASS | 0 | 0.670 | 1 | 2712752 | Catalog written successfully |
| xt_spot_feeder | PASS | 0 | 5.110 | 15 | 6920 | Connected and received application payload |
| xt_spot_symbol_provider | PASS | 0 | 0.400 | 1 | 1110946 | Catalog written successfully |

## Crypto.com follow-up

At 03:18:48 Singapore time, the same perpetual feeder connected with the same five-second limit.
It exited with code 0 after 5.309 seconds and received 53 application messages
(25,826 payload bytes). Of those, 52 carried market data for `BTCUSD-PERP` on
`book`, `ticker`, `trade`. The follow-up logs are in the run directory under `crypto_com_perp_feeder.retry.*`.
