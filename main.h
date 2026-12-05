#ifndef PARKWISE_MAIN_H
#define PARKWISE_MAIN_H

#include <string>
#include <vector>

// Integration contract (other modules are still being implemented):
// ParkingLot exposes loadVipMembers, restoreState and exportState.
// storage exposes readLines/writeLines; ui exposes runMenu(ParkingLot&).
class ParkingLot;

// File names are resolved relative to the selected data directory.
struct AppConfig {
    std::string dataDir = "data";
};

struct StateFiles {
    std::vector<std::string> parking;
    std::vector<std::string> history;
    std::vector<std::string> clock;
};

// Read all persistent records before restoring the parking manager.
bool loadApplication(ParkingLot& lot, const AppConfig& config);

// Serialize and save the current state; report any write failure.
bool saveApplication(const ParkingLot& lot, const AppConfig& config);

#endif
