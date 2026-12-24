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
    template <typename Traits> struct asio_service
    {
        class context_mixin
        {
        public:
            [[nodiscard]] boost::asio::io_context& get_io() noexcept
            {
                return io_;
            }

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
                return timer{io_.get_executor(), std::move(name)};
            }

        private:
            // Keep io_context dependent until the assembly is instantiated. Importing its full
            // definition here makes GCC 16 emit duplicate Boost.Asio symbols in Debug builds.
            std::conditional_t<true, boost::asio::io_context, Traits> io_;

            // The timestamp supplied by the event source stays fixed during dispatch.
            clock::time_point current_time_{};
        };
    };
} // namespace nom
