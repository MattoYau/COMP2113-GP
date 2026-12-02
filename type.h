#pragma once

// The two parking zones.
enum class Zone { Regular, Vip };

// A slot inside one zone: which row, which column.
struct Spot {
    int row;
    int col;
};