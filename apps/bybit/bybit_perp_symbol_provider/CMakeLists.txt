# SPDX-FileCopyrightText: 2026 Alexey Tkachenko
# SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

nom_app(bybit_perp_symbol_provider
    BUILD_FOR complete release clang asan ci
    IMPORT_STD SOURCES main.cpp config.h ../../symbol_catalog.h ../../common_app_nodes.h
    DEPS Boost::url Boost::headers nom::asio_comm nom::core)
