#include "engine/spatial/spatial_partition.hpp"
#include <iostream>
#include <vector>

int main() {
    using engine::spatial::SpatialPartition;
    using engine::spatial::WorldAsset;

    const std::vector<WorldAsset> assets{
        {1, 150.0f, 200.0f, "tree"},
        {2, 2200.0f, 500.0f, "rock"},
        {3, 4100.0f, 2150.0f, "building"},
        {4, 2100.0f, 2150.0f, "tree"}
    };

    SpatialPartition partition;
    partition.processAssets(assets);
    std::cout << "Active chunks: " << partition.chunkCount() << '\n';
    for (const auto& [coord, chunk] : partition.chunks()) {
        std::cout << "Chunk (" << coord.x << ", " << coord.y << "): "
                  << chunk.assets.size() << " asset(s)\n";
    }
    return 0;
}
