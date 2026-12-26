#pragma once

#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
#include <utility>

// Both the original 8 m grid and the caldera export are exercised while
// the stacked mountain and flight branches advance independently.
template<class Mountain>
bool LoadGrid(Mountain& mountain)
{
    std::ifstream file("Content/Mountain/Hokkaido.bin", std::ios::binary);
    const std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>{file}, {});
    if (bytes.empty()) return false;
    if constexpr (requires { mountain.LoadBlenderGrid(bytes); })
    {
        return mountain.LoadBlenderGrid(bytes);
    }
    else
    {
        std::vector<float> heights;
        for (std::size_t i = 0; i + 1 < bytes.size(); i += 2)
        {
            const int cm = bytes[i] + 256 * bytes[i + 1];
            heights.push_back((cm < 32768 ? cm : cm - 65536) * 0.01f);
        }
        return mountain.SetHeightmap(8, std::move(heights));
    }
}
