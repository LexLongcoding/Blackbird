// Blackbird - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <vector>
#include <string>
#include <memory>

namespace bb
{
// Immutable sample loaded by the plugin layer; shared with the audio thread by shared_ptr.
struct SampleData
{
    std::vector<float> left, right; // right empty for mono
    double sampleRate = 44100.0;
    std::string name, path;
    int length() const { return (int) left.size(); }
};
using SamplePtr = std::shared_ptr<const SampleData>;
} // namespace bb
