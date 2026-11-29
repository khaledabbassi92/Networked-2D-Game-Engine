#pragma once

#include <cmath>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace engine::spatial {

struct CellCoord {
    int x{};
    int y{};
    friend bool operator==(const CellCoord& a, const CellCoord& b) noexcept {
        return a.x == b.x && a.y == b.y;
    }
};

struct CellCoordHash {
    std::size_t operator()(const CellCoord& cell) const noexcept {
        const auto hx = std::hash<int>{}(cell.x);
        const auto hy = std::hash<int>{}(cell.y);
        return hx ^ (hy + 0x9e3779b9U + (hx << 6U) + (hx >> 2U));
    }
};

struct SpatialItem {
    int id{};
    float x{};
    float y{};
    std::string type;
};

class SpatialGrid {
public:
    explicit SpatialGrid(float cell_size = 2048.0F) : cell_size_(cell_size) {
        if (!std::isfinite(cell_size_) || cell_size_ <= 0.0F)
            throw std::invalid_argument("SpatialGrid cell size must be finite and positive");
    }

    void rebuild(const std::vector<SpatialItem>& items) {
        cells_.clear();
        for (const auto& item : items) {
            if (!std::isfinite(item.x) || !std::isfinite(item.y))
                continue;
            const CellCoord cell{to_cell(item.x), to_cell(item.y)};
            cells_[cell].push_back(item);
        }
    }

    const std::vector<SpatialItem>& query_cell(CellCoord cell) const noexcept {
        static const std::vector<SpatialItem> empty;
        const auto it = cells_.find(cell);
        return it == cells_.end() ? empty : it->second;
    }

    std::size_t cell_count() const noexcept { return cells_.size(); }
    float cell_size() const noexcept { return cell_size_; }

private:
    int to_cell(float coordinate) const {
        const double value = std::floor(static_cast<double>(coordinate) / cell_size_);
        if (value < static_cast<double>(-2147483647 - 1) || value > 2147483647.0)
            throw std::out_of_range("SpatialGrid coordinate exceeds supported cell range");
        return static_cast<int>(value);
    }

    float cell_size_;
    std::unordered_map<CellCoord, std::vector<SpatialItem>, CellCoordHash> cells_;
};

} // namespace engine::spatial
