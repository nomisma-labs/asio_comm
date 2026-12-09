// SPDX-FileCopyrightText: 2026 Alexey Tkachenko
// SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

#pragma once

import std;
import nom.core;

// Normalize a copy for the wire; validation leaves configured/displayed identifiers unchanged.
inline std::string normalized_symbol(std::string symbol)
{
    const auto& facet = std::use_facet<std::ctype<char>>(std::locale::classic());

    facet.toupper(symbol.data(), symbol.data() + symbol.size());
    return symbol;
}

inline std::string_view wire_channel(std::string_view channel)
{
    if (channel == "ticker")
        return "tickers";
    if (channel == "trade")
        return "trades";
    if (channel == "depth")
        return "books";
    return {};
}

struct app_config
{
    static constexpr bool require_completion = false;
    // The public socket selects the contract by instId in each subscription.
    std::string endpoint{"wss://ws.okx.com/ws/v5/public"};
    std::vector<std::string> symbols{"BTC-USDT-SWAP"};
    std::vector<std::string> channels{"ticker", "trade", "depth"};
    std::optional<unsigned> exit_after_sec{};
    nom::log_config log{.level = {nom::log_level::info}};

    [[nodiscard]] std::expected<void, std::string> validate() const
    {
        // Use the same URL contract as web_socket, reporting invalid input without propagating it.
        try
        {
            if (nom::url(endpoint).scheme() != "wss")
                return std::unexpected("The endpoint must use wss://");
        }
        catch (const std::invalid_argument& error)
        {
            return std::unexpected(std::string(error.what()));
        }
        if (symbols.empty() || channels.empty())
            return std::unexpected("Select at least one symbol and one channel");
        for (const auto& channel : channels)
            if (wire_channel(channel).empty())
                return std::unexpected("Unknown channel: " + channel + " (expected ticker, trade, depth)");

        // Count the JSON envelope and separators as well as each channel/instId pair.
        // https://www.okx.com/docs-v5/en/#overview-websocket-subscribe
        std::size_t bytes = std::string_view(R"({"op":"subscribe","args":[]})").size();
        for (const auto& symbol : symbols)
        {
            const auto instrument = normalized_symbol(symbol);
            // OKX also uses underscores in instrument families such as BTC-USD_UM.
            if (instrument.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != std::string::npos)
                return std::unexpected("Invalid character in symbol: " + symbol);
            if (!instrument.ends_with("-SWAP") || std::ranges::count(instrument, '-') != 2 ||
                instrument.front() == '-' || instrument.contains("--"))
                return std::unexpected("Expected a perpetual swap instrument, e.g. BTC-USDT-SWAP");
            for (const auto& channel : channels)
            {
                bytes += std::string_view(R"({"channel":"","instId":""})").size() + wire_channel(channel).size() +
                         symbol.size();
                if (bytes > 64 * 1024)
                    return std::unexpected("The subscription request exceeds OKX's 64 KiB limit");
                ++bytes; // Reserve the comma before the next pair.
            }
        }
        return {};
    }
};

inline std::vector<std::string> split_list(std::string_view value)
{
    std::vector<std::string> result;
    for (auto item : std::views::split(value, ','))
        result.emplace_back(item.begin(), item.end());
    return result;
}

inline app_config parse_arguments(int argc, char** argv)
{
    app_config config;
    for (int i = 1; i < argc; ++i)
    {
        const std::string_view option{argv[i]};
        if (option != "--symbols" && option != "--channels" && option != "--endpoint" && option != "--exit-after-sec")
            throw std::invalid_argument("Unknown option: " + std::string(option));
        if (++i == argc)
            throw std::invalid_argument("Missing value for " + std::string(option));
        if (option == "--symbols")
            config.symbols = split_list(argv[i]);
        else if (option == "--channels")
            config.channels = split_list(argv[i]);
        else if (option == "--endpoint")
            config.endpoint = argv[i];
        else if (option == "--exit-after-sec")
        {
            const std::string_view seconds_text{argv[i]};
            unsigned seconds{};
            const auto [end, error] =
                std::from_chars(seconds_text.data(), seconds_text.data() + seconds_text.size(), seconds);
            if (error != std::errc{} || end != seconds_text.data() + seconds_text.size())
                throw std::invalid_argument("--exit-after-sec must be an unsigned number of seconds (0 is allowed)");
            config.exit_after_sec = seconds;
        }
    }
    return config;
}
