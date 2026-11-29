#include <engine/spatial/spatial_grid.hpp>
#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

int main() {
    using engine::spatial::CellCoord;
    using engine::spatial::SpatialGrid;
    using engine::spatial::SpatialItem;

    SpatialGrid grid(100.0F);
    grid.rebuild({{1, 10, 10, "tree"}, {2, 99, 40, "rock"},
                  {3, 100, 0, "wall"}, {4, -1, -1, "spawn"},
                  {5, std::nanf(""), 0, "invalid"}});

    assert(grid.cell_count() == 3);
    assert(grid.query_cell({0, 0}).size() == 2);
    assert(grid.query_cell({1, 0}).size() == 1);
    assert(grid.query_cell({-1, -1}).size() == 1);
    assert(grid.query_cell({42, 42}).empty());

    bool rejected = false;
    try { SpatialGrid invalid(0.0F); } catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    grid.rebuild({{6, 200, 200, "new"}});
    assert(grid.cell_count() == 1);
    assert(grid.query_cell({2, 2}).front().id == 6);
    std::cout << "SpatialGrid tests passed\n";
}
