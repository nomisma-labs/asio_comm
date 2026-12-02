// SPDX-FileCopyrightText: 2026 Alexey Tkachenko
// SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

export module nom.asio_comm:events;

import std;
import nom.core;

export namespace nom::event
{
    struct on_connected
    {
        clock::time_point ts{};
    };

    struct on_disconnected
    {
        clock::time_point ts{};
        std::string reason;
    };

    struct ws_data
    {
        clock::time_point ts{};
        std::span<const char> data;

        std::string_view sv_data() const noexcept
        {
            return {data.data(), data.size()};
        }
    };

    struct network_error
    {
        clock::time_point ts{};
        std::string description;
        std::string message;
    };
} // namespace nom::event
