// SPDX-FileCopyrightText: 2026 Alexey Tkachenko
// SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

#include <json_config/nlohmann_json.h>

#include "../../common_app_nodes.h"

import std;
import nom.asio_comm;
import nom.core;

#include "../../symbol_catalog.h"
#include "config.h"

namespace nom::event
{
    // The borrowed response is consumed synchronously by the relay.
    struct symbol_information
    {
        clock::time_point ts;
        std::string_view source;
        std::string_view data;
    };
} // namespace nom::event

template <typename Traits> struct symbol_output
{
    void on_response(const nom::event::symbol_information& event)
    {
        std::cout << event.data << '\n';
        std::cout.flush();
        if (!std::cout)
        {
            std::cerr << "Failed to write symbol information\n";
            nom::relay<Traits>::pass_response(this, nom::event::feed_event::failed);
            return;
        }
        std::cerr << "Received " << event.data.size() << " bytes from " << event.source << '\n';
        nom::relay<Traits>::pass_response(this, nom::event::feed_event::completed);
    }
};

template <typename Traits> class lbank_perp_client
{
public:
    explicit lbank_perp_client(const app_config& config)
        : client_(nom::ctx(this).get_io().get_executor(), nom::url(config.endpoint))
    {
        auto params = client_.params();
        params.max_response_body_size = config.max_response_size;
        params.max_pending_requests = 1;
        client_.update_params(params);
    }

    void on_request(nom::event::service_command action)
    {
        switch (action)
        {
        case nom::event::service_command::start:
            client_.connect(nom::https::https_delegate{std::ref(*this)});
            break;
        case nom::event::service_command::stop:
            client_.close();
            break;
        }
    }

    void operator()(nom::https& connection, const nom::event::on_connected&)
    {
        nom::relay<Traits>::pass_response(this, nom::event::feed_event::connected);
        if (!connection.is_connected())
            return;
        const auto timestamp =
            std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch())
                .count();
        connection.send(nom::http_request{.method = "POST",
                                          .target = connection.url().target(),
                                          .headers = {{"Accept", "application/json"},
                                                      {"Accept-Encoding", "identity"},
                                                      {"Content-Type", "application/json"},
                                                      {"ex-timestamp", std::to_string(timestamp)}},
                                          .body = R"({"category":"linear"})"});
    }

    void operator()(nom::https& connection, nom::https::request_id, const nom::http_response& response)
    {
        if (response.status_code != 200)
        {
            std::cerr << "Catalog request failed: HTTP " << response.status_code << ": "
                      << std::string_view(response.body).substr(0, 512) << '\n';
            nom::relay<Traits>::pass_response(this, nom::event::feed_event::failed);
            return;
        }
        try
        {
            const auto catalog = catalog::select(
                response.body,
                "/data/list",
                [](const catalog::json& envelope) { return envelope.at("code") == 200; },
                [](const catalog::json& instrument) { return instrument.at("category") == "linear"; });
            nom::relay<Traits>::pass_response(
                this,
                nom::event::symbol_information{.ts = response.ts, .source = connection.session_id(), .data = catalog});
        }
        catch (const std::exception& error)
        {
            std::cerr << "API error or unexpected catalog response: " << error.what() << ": "
                      << std::string_view(response.body).substr(0, 512) << '\n';
            nom::relay<Traits>::pass_response(this, nom::event::feed_event::failed);
        }
    }

    void operator()(nom::https&, const nom::event::on_disconnected& event)
    {
        std::cerr << "Disconnected before receiving a catalog: " << event.reason << '\n';
        nom::relay<Traits>::pass_response(this, nom::event::feed_event::failed);
    }

    void operator()(nom::https&, const nom::event::network_error& event)
    {
        std::cerr << event.description << ": " << event.message << '\n';
        nom::relay<Traits>::pass_response(this, nom::event::feed_event::failed);
    }

private:
    nom::https client_;
};

struct lbank_perp_assembly
    : nom::assembly<lbank_perp_assembly, nom::asio_service, app_terminator, symbol_output, lbank_perp_client>
{
};

struct app : nom::relay<lbank_perp_assembly>
{
    explicit app(const app_config& config) : nom::relay<lbank_perp_assembly>(config)
    {
    }

    int start()
    {
        request(nom::event::service_command::start);
        // Drain canceled completions while the assembly and its nodes remain alive.
        ctx().get_io().run();
        return ctx().exit_code.value_or(1);
    }
};

int main(int argc, char** argv)
{
    if (argc == 2 && std::string_view(argv[1]) == "--help")
    {
        std::cout << "Usage: lbank_perp_symbol_provider [--endpoint https://HOST/PATH] [--max-response-size BYTES]\n"
                     "Default endpoint: "
                  << app_config{}.endpoint << '\n';
        std::cout << "Optional: --exit-after-sec SECONDS (default: no runtime limit).\n"
                     "Positive limits count from connection; 0 closes before requesting a catalog.\n"
                     "Ctrl+C/SIGTERM stops during setup or retrieval. Exit 0 requires a written catalog.\n";
        return 0;
    }
    try
    {
        const auto config = parse_arguments(argc, argv);
        if (const auto valid = config.validate(); !valid)
            throw std::invalid_argument(valid.error());
        nom::init_logger(nom::main_logger);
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
