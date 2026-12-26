#pragma once

#include "HokkaidoMountain.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <random>
#include <span>
#include <vector>

namespace MountainForest
{
// scripts/winter_canopy.py bakes three variants per species, each with
// three indexed LODs. All values are little endian on Win64 and Xbox.
struct FVertex
{
    std::int16_t X, Y, Z; // millimetres
    std::uint8_t R, G, B, Well;
};
static_assert(sizeof(FVertex) == 10);

struct FMesh
{
    std::vector<FVertex> Vertices;
    std::vector<std::uint16_t> Indices;
};

using FLibrary = std::array<FMesh, 18>;

inline FLibrary Decode(std::span<const std::uint8_t> Bytes)
{
    if (Bytes.size() < 4 || std::memcmp(Bytes.data(), "JPF1", 4) != 0)
    {
        return {};
    }
    Bytes = Bytes.subspan(4);
    FLibrary Library;
    for (FMesh& Mesh : Library)
    {
        std::uint32_t Counts[2];
        if (Bytes.size() < sizeof(Counts))
        {
            return {};
        }
        std::memcpy(Counts, Bytes.data(), sizeof(Counts));
        Bytes = Bytes.subspan(sizeof(Counts));
        const auto [Vertices, Indices] = Counts;
        if (!Vertices || Vertices > 65535 || !Indices || Indices > 196608 || Indices % 3 != 0)
        {
            return {};
        }
        const auto VertexBytes = Vertices * sizeof(FVertex);
        const auto IndexBytes = Indices * sizeof(std::uint16_t);
        if (Bytes.size() < VertexBytes + IndexBytes)
        {
            return {};
        }
        Mesh.Vertices.resize(Vertices);
        Mesh.Indices.resize(Indices);
        std::memcpy(Mesh.Vertices.data(), Bytes.data(), VertexBytes);
        std::memcpy(Mesh.Indices.data(), Bytes.data() + VertexBytes, IndexBytes);
        Bytes = Bytes.subspan(VertexBytes + IndexBytes);
        if (*std::max_element(Mesh.Indices.begin(), Mesh.Indices.end()) >= Vertices)
        {
            return {};
        }
    }
    if (!Bytes.empty())
    {
        return {};
    }
    return Library;
}

struct FTree
{
    double X, Y, Scale, Yaw;
    int Variant; // 0..2 Erman birch, 3..5 Ezo spruce
};

// One loading window of 16 m stands. A slot only changes as a stand
// leaves the window or crosses a detail threshold.
constexpr int Ahead = 6;
constexpr int Behind = 3;
constexpr int Across = 5;
constexpr int Rows = Ahead + Behind + 1;
constexpr int Columns = 2 * Across + 1;

inline int Slot(int I, int J)
{
    const int Row = (I % Rows + Rows) % Rows;
    const int Col = (J % Columns + Columns) % Columns;
    return Row * Columns + Col;
}

inline int Level(int I, int J, double X, double Y)
{
    const double DX = I * 16. + 8. - X;
    const double DY = J * 16. + 8. - Y;
    const double Range2 = DX * DX + DY * DY;
    return Range2 < 20. * 20. ? 0 : Range2 < 50. * 50. ? 1 : 2;
}

template<class Starts, class Plant>
void Stand(const JapowSim::HokkaidoMountain& World, int I, int J, const Starts& Drops, Plant Add)
{
    using Biome = JapowSim::HokkaidoBiome;
    const std::uint32_t Seed = (std::uint32_t(I) * 0x9e3779b9u) ^ (std::uint32_t(J) * 0x85ebca6bu);
    std::minstd_rand Stream(Seed ^ 97u);
    const auto Site = World.At(I * 16.f, J * 16.f);
    const bool Ridge = Site.biome == Biome::VolcanicRidge;
    // Dense spruce shoulders frame the pillow field from above. Reserve
    // the main staircase and a clear lane behind the right bank.
    const bool Cliff = I >= 20 && I <= 35 && J >= 19 && J <= 25;
    const int Count = Cliff ? 3 + int(Stream() % 2) : Ridge ? int(Stream() % 2) : 1 + int(Stream() % 4);
    const int Offset = int(Stream() % 4);
    for (int K = 0; K < Count; ++K)
    {
        // A jittered 8 m lattice leaves at least four metres between trunks,
        // including at stand boundaries. Each candidate has its own seed.
        std::minstd_rand Shape(Stream());
        auto Unit = [&]() { return double(Shape()) / (std::minstd_rand::max)(); };
        const int Quadrant = (Offset + K) % 4;
        const double X = I * 16. + (Quadrant / 2) * 8. + 2. + Unit() * 4.;
        const double Y = J * 16. + (Quadrant % 2) * 8. + 2. + Unit() * 4.;
        if (Cliff && (std::abs(Y - 360.) < 9. || std::abs(Y - 376.) < 4.))
        {
            continue;
        }
        if (X < 0. || X > World.Length - 25. || std::abs(Y) > World.HalfWidth ||
            std::abs(Y - 5. * std::sin(X / 28.)) < 7. ||
            std::any_of(std::begin(Drops), std::end(Drops), [&](const auto& Drop)
            {
                return X > Drop.X - 13. && X < Drop.X + 30. && std::abs(Y - Drop.Y) < 8.;
            }))
        {
            continue;
        }
        const bool Spruce = (Cliff || Site.biome == Biome::EzoSpruce) && K % 3 != 2;
        const double Scale = Ridge && !Cliff ? .48 + .22 * Unit() : .75 + .48 * Unit();
        Add(FTree{X, Y, Scale, Unit() * 6.283185307, (Spruce ? 3 : 0) + int(Shape() % 3)});
    }
}
}
