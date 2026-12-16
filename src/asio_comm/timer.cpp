// SPDX-FileCopyrightText: 2026 Alexey Tkachenko
// SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

module;

#include <spd_logger/logging.h>

#include <boost/asio/basic_waitable_timer.hpp>

module nom.asio_comm;

import std;
import nom.core;

namespace nom
{
    struct timer::state
    {
        state(boost::asio::any_io_executor executor, std::string name)
            : wait(std::move(executor)), name(std::move(name))
        {
            if (this->name.empty())
                throw std::invalid_argument("Timer name cannot be empty");
        }

        static constexpr std::uint64_t invalid_generation = 0;
        inline static std::atomic<std::uint64_t> generation_counter{invalid_generation};

        boost::asio::basic_waitable_timer<clock> wait;
        std::string name;
        // Zero denotes a disarmed timer; every arm obtains a fresh global generation.
        std::uint64_t generation{invalid_generation};
        std::shared_ptr<const callback> handler;
    };

    timer::timer(boost::asio::any_io_executor executor, std::string name)
        : state_(std::make_shared<state>(std::move(executor), std::move(name)))
    {
    }

    timer::timer(timer&& other) noexcept = default;

    timer& timer::operator=(timer&& other) noexcept
    {
        timer incoming(std::move(other));
        state_.swap(incoming.state_);
        return *this;
    }

    timer::~timer()
    {
        cancel();
        // A queued completion can keep the state alive after the timer is gone.
        if (auto retired = std::move(state_))
            retired->handler.reset();
    }

    std::string_view timer::name() const noexcept
    {
        return state_ ? std::string_view{state_->name} : "<moved-from timer>";
    }

    void timer::set_callback(const callback& fn)
    {
        if (!state_)
            throw std::logic_error("Cannot set a callback on a moved-from timer");
        auto next = fn ? std::make_shared<const callback>(fn) : nullptr;
        state_->handler.swap(next);
    }

    timer::clock::time_point timer::arm_after(clock::duration delay)
    {
        const auto now = clock::now();
        if (delay < clock::duration::zero() || now > clock::time_point::max() - delay)
            throw std::invalid_argument("Timer delay must be nonnegative and fit the clock range");
        return arm_at(now + delay);
    }

    timer::clock::time_point timer::arm_at(clock::time_point due)
    {
        if (!state_)
            throw std::logic_error("Cannot arm a moved-from timer");
        auto generation = state::generation_counter.load(std::memory_order_relaxed);
        do
        {
            if (generation == std::numeric_limits<std::uint64_t>::max())
                throw std::overflow_error("Timer generation exhausted");
        } while (
            !state::generation_counter.compare_exchange_weak(generation, generation + 1, std::memory_order_relaxed));
        ++generation;

        cancel();
        try
        {
            state_->wait.expires_at(due);
            state_->generation = generation;
            state_->wait.async_wait(
                [pending = state_, generation](const boost::system::error_code& error)
                {
                    // This check handles both:
                    // 1. Cancellation before expiry: pending->generation is invalid_generation.
                    // 2. Late cancellation of a queued successful expiry, too late for operation_aborted.
                    // If rearmed meanwhile, pending->generation holds a fresh ID instead. In either case,
                    // ignore the obsolete completion without touching the current wait or its callback.
                    if (pending->generation != generation)
                        return;
                    if (error)
                    {
                        char message[256];
                        LFATAL("Timer {} completion error for generation {}: {}:{} ({})",
                               pending->name,
                               generation,
                               error.category().name(),
                               error.value(),
                               error.message(message, sizeof(message)));
                    }
                    pending->generation = state::invalid_generation;
                    // Keep the active callback alive if it replaces itself or destroys the timer.
                    const auto completion = pending->handler;
                    if (!completion)
                        throw std::runtime_error("Timer " + pending->name + " has no callback");
                    (*completion)();
                });
        }
        catch (...)
        {
            cancel();
            throw;
        }
        return due;
    }

    bool timer::cancel() noexcept
    {
        if (!is_armed())
            return false;

        // Invalidate before touching the backend; a queued successful expiry must also be suppressed.
        state_->generation = state::invalid_generation;
        try
        {
            state_->wait.cancel();
        }
        catch (...)
        {
            // Logical cancellation still holds; destruction/cancel must not invoke user code or throw.
        }
        return true;
    }

    bool timer::is_armed() const noexcept
    {
        return state_ && state_->generation != state::invalid_generation;
    }
} // namespace nom
