// SPDX-FileCopyrightText: 2026 Alexey Tkachenko
// SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

module;

#include <boost/asio/ts/netfwd.hpp>

export module nom.asio_comm:asio_service;

export namespace nom
{
    template <typename Traits> class asio_service
    {
        template <typename IoContext> struct context_storage
        {
            IoContext io;
        };

    public:
        using context_mixin = context_storage<boost::asio::io_context>;
    };
} // namespace nom
