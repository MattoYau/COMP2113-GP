#include "freepool.h"

FreeSpotPool::FreeSpotPool(int rows, int cols) {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            Spot s;
            s.row = r;
            s.col = c;
            free_.push_back(s);
        }
    }
}

bool FreeSpotPool::take(Spot& out) {
    if (free_.empty()) return false;
    out = free_.back();
    free_.pop_back();
    return true;
}

void FreeSpotPool::put(Spot s) {
    free_.push_back(s);
}

int  FreeSpotPool::size()  const { return (int)free_.size(); }
bool FreeSpotPool::empty() const { return free_.empty(); }