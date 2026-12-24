// SPDX-FileCopyrightText: 2026 Alexey Tkachenko
// SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

module;

#include <boost/asio/ts/netfwd.hpp>

export module nom.asio_comm:asio_service;

import std;
import nom.core;
import :timer;

export namespace nom
{
    template <typename Traits> class asio_service
    {
        template <typename IoContext> struct context_storage
        {
            IoContext io;

            [[nodiscard]] clock::time_point current_time() const noexcept
            {
                return current_time_;
            }

            void update_time(clock::time_point ts) noexcept
            {
                current_time_ = ts;
            }

            [[nodiscard]] timer create_timer(std::string name = "timer")
            {
                return timer{io.get_executor(), std::move(name)};
            }

        private:
            // The timestamp supplied by the event source stays fixed during dispatch.
            clock::time_point current_time_{};
        };

    public:
        using context_mixin = context_storage<boost::asio::io_context>;
    };
} // namespace nom
