#include "src/map/MazeMap.h"

namespace maze {

MazeMap::MazeMap() = default;

MazeMap::MazeMap(int rows, int cols)
    : rows_(rows), cols_(cols), cells_(static_cast<std::size_t>(rows * cols), CellType::Wall) {}

int MazeMap::rows() const {
    return rows_;
}

int MazeMap::cols() const {
    return cols_;
}

bool MazeMap::inBounds(const GridPos &pos) const {
    return pos.row >= 0 && pos.row < rows_ && pos.col >= 0 && pos.col < cols_;
}

bool MazeMap::isWalkable(const GridPos &pos) const {
    return inBounds(pos) && cellAt(pos) != CellType::Wall;
}

bool MazeMap::isWalkable(int row, int col) const {
    return isWalkable(GridPos{row, col});
}

CellType MazeMap::cellAt(const GridPos &pos) const {
    return cells_[static_cast<std::size_t>(indexOf(pos))];
}

void MazeMap::setCell(const GridPos &pos, CellType type) {
    if (inBounds(pos)) {
        cells_[static_cast<std::size_t>(indexOf(pos))] = type;
    }
}

const GridPos &MazeMap::start() const {
    return start_;
}

const GridPos &MazeMap::exit() const {
    return exit_;
}

void MazeMap::setStart(const GridPos &pos) {
    start_ = pos;
    setCell(pos, CellType::Floor);
}

void MazeMap::setExit(const GridPos &pos) {
    if (inBounds(exit_) && cellAt(exit_) == CellType::Exit) {
        setCell(exit_, CellType::Floor);
    }
    exit_ = pos;
    setCell(pos, CellType::Exit);
}

std::vector<GridPos> MazeMap::neighbors(const GridPos &pos) const {
    static const GridPos offsets[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    std::vector<GridPos> result;
    for (const auto &offset : offsets) {
        GridPos next{pos.row + offset.row, pos.col + offset.col};
        if (inBounds(next)) {
            result.push_back(next);
        }
    }
    return result;
}

std::vector<GridPos> MazeMap::walkableCells() const {
    std::vector<GridPos> cells;
    for (int row = 0; row < rows_; ++row) {
        for (int col = 0; col < cols_; ++col) {
            GridPos pos{row, col};
            if (isWalkable(pos)) {
                cells.push_back(pos);
            }
        }
    }
    return cells;
}

int MazeMap::indexOf(const GridPos &pos) const {
    return pos.row * cols_ + pos.col;
}

}  // namespace maze

