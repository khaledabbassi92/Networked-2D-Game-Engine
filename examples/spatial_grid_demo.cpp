#include <engine/spatial/spatial_grid.hpp>
#include <iostream>
#include <vector>

int main() {
    engine::spatial::SpatialGrid grid(2048.0F);
    grid.rebuild({
        {1, 150.0F, 200.0F, "tree"},
        {2, 2200.0F, 500.0F, "rock"},
        {3, 4100.0F, 2150.0F, "building"},
        {4, 2100.0F, 2150.0F, "tree"},
    });
    std::cout << "Active spatial cells: " << grid.cell_count() << '\n';
    for (int y = -1; y <= 2; ++y) {
        for (int x = -1; x <= 2; ++x) {
            const auto& items = grid.query_cell({x, y});
            if (!items.empty())
                std::cout << "Cell (" << x << ", " << y << "): " << items.size() << " item(s)\n";
        }
    }
}
