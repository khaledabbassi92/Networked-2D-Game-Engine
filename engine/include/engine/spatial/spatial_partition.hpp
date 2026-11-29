#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

namespace engine::spatial {

inline constexpr float kChunkSize = 2048.0f;

struct ChunkCoord {
    int x{};
    int y{};
    friend bool operator==(const ChunkCoord& a, const ChunkCoord& b) noexcept {
        return a.x == b.x && a.y == b.y;
    }
};

struct ChunkHash {
    std::size_t operator()(const ChunkCoord& c) const noexcept {
        const auto hx = std::hash<int>{}(c.x);
        const auto hy = std::hash<int>{}(c.y);
        return hx ^ (hy + 0x9e3779b9U + (hx << 6U) + (hx >> 2U));
    }
};

struct WorldAsset {
    int id{};
    float x{};
    float y{};
    std::string type;
};

struct Chunk {
    ChunkCoord coord;
    std::vector<WorldAsset> assets;
};

class SpatialPartition {
public:
    void processAssets(const std::vector<WorldAsset>& assets) {
        grid_.clear();
        for (const auto& asset : assets) {
            if (!std::isfinite(asset.x) || !std::isfinite(asset.y))
                throw std::invalid_argument("asset coordinates must be finite");
            const double chunkX = std::floor(static_cast<double>(asset.x) / kChunkSize);
            const double chunkY = std::floor(static_cast<double>(asset.y) / kChunkSize);
            const double minCoord = static_cast<double>(std::numeric_limits<int>::min());
            const double maxCoord = static_cast<double>(std::numeric_limits<int>::max());
            if (chunkX < minCoord || chunkX > maxCoord ||
                chunkY < minCoord || chunkY > maxCoord)
                throw std::out_of_range("asset coordinates exceed spatial-grid range");
            const ChunkCoord coord{
                static_cast<int>(chunkX),
                static_cast<int>(chunkY)
            };
            auto& chunk = grid_[coord];
            chunk.coord = coord;
            chunk.assets.push_back(asset);
        }
    }

    const Chunk* findChunk(ChunkCoord coord) const noexcept {
        const auto it = grid_.find(coord);
        return it == grid_.end() ? nullptr : &it->second;
    }

    std::size_t chunkCount() const noexcept { return grid_.size(); }
    const auto& chunks() const noexcept { return grid_; }

private:
    std::unordered_map<ChunkCoord, Chunk, ChunkHash> grid_;
};

} // namespace engine::spatial
