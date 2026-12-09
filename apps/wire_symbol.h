// SPDX-FileCopyrightText: 2026 Alexey Tkachenko
// SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

#pragma once

#include <boost/locale/utf.hpp>

import std;

// These venues list UTF-8 token names. Exclude ASCII delimiters that could alter a JSON string or topic.
inline bool valid_wire_symbol(std::string_view value, std::string_view separators)
{
    auto pos = value.begin();
    while (pos != value.end())
    {
        const auto cp = boost::locale::utf::utf_traits<char>::decode(pos, value.end());
        if (cp == boost::locale::utf::illegal || cp == boost::locale::utf::incomplete)
            return false;
        if (cp < 128 && !(('A' <= cp && cp <= 'Z') || ('a' <= cp && cp <= 'z') || ('0' <= cp && cp <= '9') ||
                          separators.contains(static_cast<char>(cp))))
            return false;
    }
    return !value.empty();
}
