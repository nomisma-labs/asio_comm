// SPDX-FileCopyrightText: 2026 Alexey Tkachenko
// SPDX-License-Identifier: LicenseRef-Sustainable-Use-1.0

#pragma once

#include <json_config/nlohmann_json.h>

import std;

namespace catalog
{
    using json = nlohmann::json;

    // Keep the exchange envelope and every field of a matching instrument.
    // Preserve the original wire bytes when the endpoint already selected the requested market.
    inline std::string select(std::string_view body, const char* path, auto valid_response, auto matches_product)
    {
        auto envelope = json::parse(body);
        if (!valid_response(envelope))
            throw std::runtime_error("Unexpected catalog response");
        auto& rows = envelope.at(json::json_pointer(path)).get_ref<json::array_t&>();
        const auto removed = std::erase_if(rows, [&](const json& row) { return !matches_product(row); });
        if (rows.empty())
            throw std::runtime_error("Catalog contains no matching instruments");
        return removed ? envelope.dump() : std::string(body);
    }
} // namespace catalog
