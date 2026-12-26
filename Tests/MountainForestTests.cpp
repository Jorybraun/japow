// Compile standalone with C++20 and run from the repo root.
#include "../Source/Japow/Private/MountainForest.h"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <set>

using namespace MountainForest;

int main()
{
    std::ifstream File("Content/Mountain/WinterCanopy.bin", std::ios::binary);
    std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File), {});
    const auto Trees = Decode(Bytes);
    for (int Variant = 0; Variant < 6; ++Variant)
    {
        std::size_t Previous = 16000;
        for (int Lod = 0; Lod < 3; ++Lod)
        {
            const FMesh& Mesh = Trees[Variant * 3 + Lod];
            const auto Triangles = Mesh.Indices.size() / 3;
            assert(Triangles > 0 && Triangles < Previous);
            Previous = Triangles;
            bool Root = false, Leader = false, Well = false;
            std::set<int> Palette;
            for (const auto& V : Mesh.Vertices)
            {
                // Bank placement reserves this radius for any rotation.
                assert(std::hypot(V.X, V.Y) < 5000. && V.Z > -1300 && V.Z < 13000);
                Root |= V.Z < -1000;
                Leader |= V.Z > 12000;
                Well |= V.Well != 0;
                Palette.insert((V.R << 16) | (V.G << 8) | V.B);
            }
            assert(Root && Leader && Well == (Lod < 2));
            assert(Palette.size() >= 6);
        }
    }

    // No partial library when packaging an interrupted bake or bad index.
    Bytes.back() = 0xff;
    assert(Decode(Bytes)[0].Vertices.empty());
    Bytes.pop_back();
    assert(Decode(Bytes)[0].Vertices.empty());

    struct FStart { double X, Y; };
    const FStart Starts[] = {{1428., -30.}};
    JapowSim::HokkaidoMountain World;
    for (const FStart Centre : {Starts[0], FStart{3000., 900.}, FStart{2800., -1080.}})
    {
        std::set<int> Slots;
        int Count = 0;
        std::size_t Triangles = 0;
        const int Row = int(Centre.X / 16.);
        const int Col = int(std::floor(Centre.Y / 16.));
        for (int I = Row - Behind; I <= Row + Ahead; ++I)
        {
            for (int J = Col - Across; J <= Col + Across; ++J)
            {
                assert(Slots.insert(Slot(I, J)).second);
                const int Lod = Level(I, J, Centre.X, Centre.Y);
                Stand(World, I, J, Starts, [&](const FTree& Tree)
                {
                    assert(Tree.X >= I * 16. + 2. && Tree.X <= I * 16. + 14.);
                    assert(Tree.Y >= J * 16. + 2. && Tree.Y <= J * 16. + 14.);
                    assert(Tree.X <= Starts[0].X - 13. || Tree.X >= Starts[0].X + 30. ||
                           std::abs(Tree.Y - Starts[0].Y) >= 8.);
                    assert(Tree.Variant >= 0 && Tree.Variant < 6);
                    Triangles += Trees[Tree.Variant * 3 + Lod].Indices.size() / 3;
                    ++Count;
                });
            }
        }
        assert(Count > 0 && Triangles < 650000);
        std::printf("Stand window %.0f %.0f, %d trees, %zu unculled triangles\n",
                    Centre.X, Centre.Y, Count, Triangles);
    }
}
