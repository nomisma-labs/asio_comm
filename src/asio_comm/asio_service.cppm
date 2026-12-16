// SPDX-FileCopyrightText: 2026 Alexey Tkachenko
// SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

module;

#include <boost/asio/ts/netfwd.hpp>

export module nom.asio_comm:asio_service;

import std;
import :timer;

export namespace nom
{
    template <typename Traits> class asio_service
    {
        template <typename IoContext> struct context_storage
        {
            IoContext io;

            [[nodiscard]] timer create_timer(std::string name = "timer")
            {
                return timer{io.get_executor(), std::move(name)};
            }
        };

    public:
        using context_mixin = context_storage<boost::asio::io_context>;
    };
} // namespace nom
