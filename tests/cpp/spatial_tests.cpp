#include "engine/spatial/spatial_partition.hpp"

#include <cassert>
#include <cmath>
#include <stdexcept>
#include <limits>
#include <vector>

int main() {
    using namespace engine::spatial;

    SpatialPartition partition;
    partition.processAssets({
        {1, 0.0f, 0.0f, "origin"},
        {2, 2047.9f, 12.0f, "same-chunk"},
        {3, 2048.0f, 0.0f, "next-chunk"},
        {4, -0.1f, -2048.0f, "negative"}
    });

    assert(partition.chunkCount() == 3);
    const auto* origin = partition.findChunk({0, 0});
    assert(origin != nullptr && origin->assets.size() == 2);
    const auto* next = partition.findChunk({1, 0});
    assert(next != nullptr && next->assets.size() == 1);
    const auto* negative = partition.findChunk({-1, -1});
    assert(negative != nullptr && negative->assets.size() == 1);
    assert(partition.findChunk({99, 99}) == nullptr);

    partition.processAssets({});
    assert(partition.chunkCount() == 0);

    bool rejected = false;
    try {
        partition.processAssets({{5, std::numeric_limits<float>::infinity(), 0.0f, "invalid"}});
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);

    rejected = false;
    try {
        partition.processAssets({{6, std::numeric_limits<float>::max(), 0.0f, "out-of-range"}});
    } catch (const std::out_of_range&) {
        rejected = true;
    }
    assert(rejected);
    return 0;
}
