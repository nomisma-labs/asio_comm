// SPDX-FileCopyrightText: 2026 Alexey Tkachenko
// SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

module;

#include <boost/asio/ts/netfwd.hpp>

export module nom.asio_comm:timer;

import std;
import nom.core;

export namespace nom
{
    class timer
    {
        struct state;

    public:
        using clock = nom::clock;
        using callback = std::function<void()>;

        explicit timer(boost::asio::any_io_executor executor, std::string name = "timer");
        timer(const timer&) = delete;
        timer& operator=(const timer&) = delete;
        timer(timer&& other) noexcept;
        timer& operator=(timer&& other) noexcept;
        ~timer();

        [[nodiscard]] std::string_view name() const noexcept;
        friend std::ostream& operator<<(std::ostream& os, const timer& value)
        {
            return os << value.name();
        }

        // The callback stays installed across cancellation and expiry. Replacing it leaves the deadline intact.
        void set_callback(const callback& fn);
        // Rearming cancels the previous wait. Past/current deadlines are dispatched asynchronously.
        clock::time_point arm_at(clock::time_point due);
        clock::time_point arm_after(clock::duration delay);
        // True if an armed generation was invalidated, even if its expiry was already queued.
        bool cancel() noexcept;
        [[nodiscard]] bool is_armed() const noexcept;

    private:
        std::shared_ptr<state> state_;
    };
} // namespace nom
