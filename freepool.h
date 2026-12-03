#pragma once

#include <vector>

#include "type.h"

// A pool of free slots belonging to ONE zone.
class FreeSpotPool {
public:
    // rows x cols = the size of this zone (10x10 or 4x5)
    FreeSpotPool(int rows, int cols);
    const std::vector<Spot>& list() const { return free_; }
    // take one free slot; false if the zone is full
    bool take(Spot& out);

    // put a slot back
    void put(Spot s);

    int  size()  const;    // how many are still free
    bool empty() const;    // is the zone full?

private:
    std::vector<Spot> free_;
};