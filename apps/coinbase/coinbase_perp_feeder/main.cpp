// SPDX-FileCopyrightText: 2026 Alexey Tkachenko
// SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

#include <json_config/nlohmann_json.h>

#include "../../common_app_nodes.h"

import std;
import nom.asio_comm;
import nom.core;

#include "config.h"

namespace nom::event
{
    // Borrowed views are consumed synchronously by the relay before the WebSocket callback returns.
    struct market_data
    {
        clock::time_point ts;
        std::string_view source;
        std::string_view data;
    };
} // namespace nom::event

// Batch public ticker, trade and book channels into one JSON-RPC subscription.
// https://docs.cdp.coinbase.com/coinbase-app/advanced-trade-apis/websocket/websocket-endpoints
std::vector<std::string> subscription_channels(const app_config& config)
{
    std::vector<std::string> channels;
    for (const auto& value : config.symbols)
    {
        const auto symbol = normalized_symbol(value);
        for (const auto& channel : config.channels)
        {
            const auto name = channel == "ticker" ? "ticker" : channel == "trade" ? "trades" : "book";
            channels.push_back(std::string(name) + '.' + symbol + ".100ms");
        }
    }
    return channels;
}

template <typename Traits> struct market_data_logger
{
    struct context_mixin
    {
        // Count relayed application payloads, which may include acknowledgements and heartbeats.
        std::uint64_t received_messages{};
        std::uint64_t received_payload_bytes{};
    };

    void on_response(const nom::event::market_data& event)
    {
        ++nom::ctx(this).received_messages;
        nom::ctx(this).received_payload_bytes += event.data.size();
        LINFO("{}", event.data);
    }
};

template <typename Traits> class coinbase_perp_client
{
public:
    explicit coinbase_perp_client(const app_config& config)
        : channels_(subscription_channels(config)),
          client_(nom::ctx(this).get_io().get_executor(), nom::url(config.endpoint))
    {
        // Control probes check connection availability on quiet feeds. We do not enable
        // public/set_heartbeat: that separate application protocol requires public/test replies
        // to test_request notifications, which control Pongs cannot satisfy.
        // https://docs.deribit.com/api-reference/session-management/public-set_heartbeat
        auto params = client_.params();
        params.active_ping = nom::ws_params::client_ping_probe{};
        client_.update_params(params);
    }

    void on_request(nom::event::service_command command)
    {
        switch (command)
        {
        case nom::event::service_command::start:
        {
            std::ostringstream address;
            address << client_.url();
            LINFO("Connecting to {}", address.str());
            client_.connect(nom::web_socket::ws_delegate{std::ref(*this)});
            break;
        }
        case nom::event::service_command::stop:
            client_.close();
            break;
        }
    }

    void operator()(nom::web_socket& connection, const nom::event::on_connected&)
    {
        // Connect -> public/subscribe -> id:1 result:[accepted channels] or error -> notifications.
        LINFO("Connected: {}", connection.session_id());
        nom::relay<Traits>::pass_response(this, nom::event::feed_event::connected);
        // A response handler may close the connection before subscription.
        if (!connection.is_connected())
            return;
        const nlohmann::json request = {
            {"jsonrpc", "2.0"}, {"id", 1}, {"method", "public/subscribe"}, {"params", {{"channels", channels_}}}};
        const auto payload = request.dump();
        LINFO("Subscribing: {}", payload);
        if (!connection.send(payload))
        {
            LERROR("Subscription send failed");
            nom::relay<Traits>::pass_response(this, nom::event::feed_event::failed);
        }
    }

    void operator()(nom::web_socket& connection, const nom::event::ws_data& event)
    {
        const auto data = event.sv_data();
        if (!subscribed_ && data.contains("\"id\""))
        {
            // A venue can acknowledge only part of the requested set, including an empty result.
            const auto reply = nlohmann::json::parse(data, nullptr, false);
            if (reply.is_object() && reply.contains("id") && reply["id"] == 1)
            {
                const auto accepted = reply.find("result");
                if (accepted == reply.end() || !accepted->is_array() ||
                    !std::ranges::all_of(*accepted, [](const auto& value) { return value.is_string(); }) ||
                    !std::ranges::is_permutation(channels_, accepted->get<std::vector<std::string>>()))
                {
                    LERROR("Subscription rejected or incomplete: {}", data);
                    nom::relay<Traits>::pass_response(this, nom::event::feed_event::failed);
                    return;
                }
                subscribed_ = true;
            }
        }
        nom::relay<Traits>::pass_response(
            this, nom::event::market_data{.ts = event.ts, .source = connection.session_id(), .data = event.sv_data()});
    }

    void operator()(nom::web_socket&, const nom::event::on_disconnected& event)
    {
        // Subscriptions belong to this connection. A continuous consumer would reconnect, confirm its
        // subscriptions and rebuild from the new snapshot; this example reports the interruption and exits.
        LWARN("Disconnected: {}", event.reason);
        nom::relay<Traits>::pass_response(this, nom::event::feed_event::failed);
    }

    void operator()(nom::web_socket&, const nom::event::network_error& event)
    {
        LERROR("{}: {}", event.description, event.message);
        nom::relay<Traits>::pass_response(this, nom::event::feed_event::failed);
    }

private:
    std::vector<std::string> channels_;
    bool subscribed_{};
    nom::web_socket client_;
};

// Keep the terminator before every other stop handler: pass_request only visits later nodes.
struct coinbase_perp_assembly
    : nom::assembly<coinbase_perp_assembly, nom::asio_service, app_terminator, market_data_logger, coinbase_perp_client>
{
};

struct app : nom::relay<coinbase_perp_assembly>
{
    explicit app(const app_config& config) : nom::relay<coinbase_perp_assembly>(config)
    {
    }

    int start()
    {
        request(nom::event::service_command::start);
        // Drain canceled handlers before destroying the nodes; do not stop the context early.
        ctx().get_io().run();
        // Stable stderr summary for tools/asio_comm/conn_test.sh; exclude log and transport overhead.
        std::cerr << "CONN_STATS messages=" << ctx().received_messages
                  << " payload_bytes=" << ctx().received_payload_bytes << '\n';
        return ctx().exit_code.value_or(1);
    }
};

int main(int argc, char** argv)
{
    if (argc == 2 && std::string_view(argv[1]) == "--help")
    {
        std::cout << "Usage: coinbase_perp_feeder [--symbols BTC_USDC-PERPETUAL,ETH_USDC-PERPETUAL]\n"
                     "                           [--channels ticker,trade,depth] [--endpoint wss://HOST/ws]\n"
                     "Defaults: BTC_USDC-PERPETUAL, all three channels, wss://streams.drb.coinbase.com/ws/api/v2.\n"
                     "Log all incoming messages until disconnected or stopped with Ctrl+C.\n";
        std::cout << "Optional: --exit-after-sec SECONDS (default: no limit).\n"
                     "0 exits after connection before subscribing; positive values count from connection.\n"
                     "Ctrl+C/SIGTERM and timeout exit successfully; failures exit with status 1.\n";
        return 0;
    }

    try
    {
        const auto config = parse_arguments(argc, argv);
        if (const auto result = config.validate(); !result)
        {
            std::cerr << result.error() << '\n';
            return 1;
        }
        nom::init_logger(nom::main_logger, config.log);
        const auto result = app(config).start();
        nom::flush_logger(nom::main_logger);
        return result;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
