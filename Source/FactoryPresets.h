// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <string>
#include <vector>
#include <utility>

namespace bb
{
struct FactoryPreset
{
    std::string name;
    std::string category;
    std::vector<std::pair<std::string, float>> values; // param id -> real value (unlisted = default)
};

const std::vector<FactoryPreset>& factoryPresets();
} // namespace bb
