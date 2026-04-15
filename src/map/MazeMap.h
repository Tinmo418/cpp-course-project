#pragma once

#include <vector>

namespace maze {

enum class CellType {
    Wall,
    Floor,
    Exit
};

struct GridPos {
    int row = 0;
    int col = 0;

    bool operator==(const GridPos &other) const {
        return row == other.row && col == other.col;
    }

    bool operator!=(const GridPos &other) const {
        return !(*this == other);
    }
};

class MazeMap {
public:
    MazeMap();
    MazeMap(int rows, int cols);

    int rows() const;
    int cols() const;

    bool inBounds(const GridPos &pos) const;
    bool isWalkable(const GridPos &pos) const;
    bool isWalkable(int row, int col) const;

    CellType cellAt(const GridPos &pos) const;
    void setCell(const GridPos &pos, CellType type);

    const GridPos &start() const;
    const GridPos &exit() const;
    void setStart(const GridPos &pos);
    void setExit(const GridPos &pos);

    std::vector<GridPos> neighbors(const GridPos &pos) const;
    std::vector<GridPos> walkableCells() const;

private:
    int rows_ = 0;
    int cols_ = 0;
    std::vector<CellType> cells_;
    GridPos start_{1, 1};
    GridPos exit_{1, 1};

    int indexOf(const GridPos &pos) const;
};

}  // namespace maze

