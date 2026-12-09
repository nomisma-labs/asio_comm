// SPDX-FileCopyrightText: 2026 Alexey Tkachenko
// SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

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

std::string subscription_request(const app_config& config)
{
    // OKX accepts all channel/instId pairs in one public subscription.
    // {"op":"subscribe","args":[{"channel":"books","instId":"BTC-USDT-SWAP"}]}
    // https://www.okx.com/docs-v5/en/#overview-websocket-subscribe
    std::string request = R"({"op":"subscribe","args":[)";
    bool first = true;
    for (const auto& symbol : config.symbols)
    {
        const auto instrument = normalized_symbol(symbol);
        for (const auto& channel : config.channels)
        {
            if (!first)
                request += ',';
            first = false;
            request += R"({"channel":")";
            request += wire_channel(channel);
            request += R"(","instId":")";
            request += instrument;
            request += R"("})";
        }
    }
    request += "]}";
    return request;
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

template <typename Traits> class okx_perp_client
{
public:
    explicit okx_perp_client(const app_config& config)
        : request_(subscription_request(config)), client_(nom::ctx(this).io.get_executor(), nom::url(config.endpoint)),
          ping_timer_(nom::ctx(this).io.get_executor())
    {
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
            ping_timer_.cancel();
            client_.close();
            break;
        }
    }

    void operator()(nom::web_socket& connection, const nom::event::on_connected&)
    {
        LINFO("Connected: {}", connection.session_id());
        nom::relay<Traits>::pass_response(this, nom::event::feed_event::connected);
        // A response handler may close the connection before subscription.
        if (!connection.is_connected())
            return;
        LINFO("Subscribing: {}", request_);
        if (!connection.send(request_))
        {
            LERROR("Subscription send failed");
            nom::relay<Traits>::pass_response(this, nom::event::feed_event::failed);
            return;
        }
        start_ping_timer();
    }

    void operator()(nom::web_socket& connection, const nom::event::ws_data& event)
    {
        // Keep contract sizes, book sequence IDs, acknowledgements and application heartbeats as received.
        nom::relay<Traits>::pass_response(
            this, nom::event::market_data{.ts = event.ts, .source = connection.session_id(), .data = event.sv_data()});
    }

    void operator()(nom::web_socket&, const nom::event::on_disconnected& event)
    {
        LWARN("Disconnected: {}", event.reason);
        nom::relay<Traits>::pass_response(this, nom::event::feed_event::failed);
    }

    void operator()(nom::web_socket&, const nom::event::network_error& event)
    {
        LERROR("{}: {}", event.description, event.message);
        nom::relay<Traits>::pass_response(this, nom::event::feed_event::failed);
    }

private:
    // The OKX feeders send a text ping every 20 seconds. The reply arrives as a text payload.
    // https://www.okx.com/docs-v5/en/#overview-websocket-connect
    void start_ping_timer()
    {
        ping_timer_.arm_after(std::chrono::seconds(20),
                              [this]
                              {
                                  if (!client_.is_connected())
                                      return;
                                  if (!client_.send("ping"))
                                  {
                                      LERROR("Heartbeat send failed");
                                      nom::relay<Traits>::pass_response(this, nom::event::feed_event::failed);
                                      return;
                                  }
                                  start_ping_timer();
                              });
    }

    std::string request_;
    nom::web_socket client_;
    nom::timer ping_timer_;
};

// Keep the terminator before every other stop handler: pass_request only visits later nodes.
struct okx_perp_assembly
    : nom::assembly<okx_perp_assembly, nom::asio_service, app_terminator, market_data_logger, okx_perp_client>
{
};

struct app : nom::relay<okx_perp_assembly>
{
    explicit app(const app_config& config) : nom::relay<okx_perp_assembly>(config)
    {
    }

    int start()
    {
        request(nom::event::service_command::start);
        // Drain canceled handlers before destroying the nodes; do not stop the context early.
        ctx().io.run();
        // The runner reads the payload totals after all callbacks drain.
        std::cerr << "CONN_STATS messages=" << ctx().received_messages
                  << " payload_bytes=" << ctx().received_payload_bytes << '\n';
        return ctx().exit_code.value_or(1);
    }
};

int main(int argc, char** argv)
{
    if (argc == 2 && std::string_view(argv[1]) == "--help")
    {
        std::cout << "Usage: okx_perp_feeder [--symbols BTC-USDT-SWAP,ETH-USDT-SWAP]\n"
                     "                       [--channels ticker,trade,depth] [--endpoint wss://HOST/ws]\n"
                     "Defaults: BTC-USDT-SWAP, all three channels, wss://ws.okx.com/ws/v5/public.\n"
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
