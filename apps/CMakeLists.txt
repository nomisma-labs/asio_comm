# SPDX-FileCopyrightText: 2026 Alexey Tkachenko
# SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

# General examples; exchange applications are grouped below without changing executable names.
add_subdirectory(asio_comm_example)
add_subdirectory(web_socket_example)
add_subdirectory(https_example)
add_subdirectory(timer_example)

add_subdirectory(binance)
add_subdirectory(bitflyer)
add_subdirectory(bitget)
add_subdirectory(bybit)
add_subdirectory(coinbase)
add_subdirectory(crypto_com)
add_subdirectory(deribit)
add_subdirectory(gate)
add_subdirectory(htx)
add_subdirectory(hyperliquid)
add_subdirectory(kraken)
add_subdirectory(kucoin)
add_subdirectory(lbank)
add_subdirectory(mexc)
add_subdirectory(okx)
add_subdirectory(upbit)
add_subdirectory(xt)

# Explicit group builds; omitting ALL preserves each app's default preset selection.
set(feeders_targets
    binance_perp_feeder
    binance_spot_feeder
    binance_spot_sbe_feeder
    bitflyer_spot_feeder
    bitget_perp_feeder
    bitget_spot_feeder
    bybit_perp_feeder
    bybit_spot_feeder
    coinbase_perp_feeder
    coinbase_spot_feeder
    crypto_com_perp_feeder
    crypto_com_spot_feeder
    deribit_perp_feeder
    deribit_spot_feeder
    gate_perp_feeder
    gate_spot_feeder
    htx_perp_feeder
    htx_spot_feeder
    hyperliquid_perp_feeder
    hyperliquid_spot_feeder
    kraken_perp_feeder
    kraken_spot_feeder
    kucoin_perp_feeder
    kucoin_spot_feeder
    lbank_perp_feeder
    lbank_spot_feeder
    mexc_perp_feeder
    mexc_spot_feeder
    okx_perp_feeder
    okx_spot_feeder
    upbit_spot_feeder
    xt_perp_feeder
    xt_spot_feeder)
add_custom_target(feeders DEPENDS ${feeders_targets})

set(providers_targets
    binance_perp_symbol_provider
    binance_spot_symbol_provider
    bitflyer_spot_symbol_provider
    bitget_perp_symbol_provider
    bitget_spot_symbol_provider
    bybit_perp_symbol_provider
    bybit_spot_symbol_provider
    coinbase_perp_symbol_provider
    coinbase_spot_symbol_provider
    crypto_com_perp_symbol_provider
    crypto_com_spot_symbol_provider
    deribit_perp_symbol_provider
    deribit_spot_symbol_provider
    gate_perp_symbol_provider
    gate_spot_symbol_provider
    htx_perp_symbol_provider
    htx_spot_symbol_provider
    hyperliquid_perp_symbol_provider
    hyperliquid_spot_symbol_provider
    kraken_perp_symbol_provider
    kraken_spot_symbol_provider
    kucoin_perp_symbol_provider
    kucoin_spot_symbol_provider
    lbank_perp_symbol_provider
    lbank_spot_symbol_provider
    mexc_perp_symbol_provider
    mexc_spot_symbol_provider
    okx_perp_symbol_provider
    okx_spot_symbol_provider
    upbit_spot_symbol_provider
    xt_perp_symbol_provider
    xt_spot_symbol_provider)
add_custom_target(providers DEPENDS ${providers_targets})

# The live runner uses the same targets as the group builds.
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/conn_test_apps.txt"
    CONTENT "$<JOIN:${feeders_targets};${providers_targets},\n>\n")

add_subdirectory(sandbox)
