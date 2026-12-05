#include "main.h"
#include "parking.h"
#include "storage.h"
#include "ui.h"
#include <array>
#include <exception>
#include <filesystem>
#include <iostream>
#include <system_error>
namespace fs = std::filesystem;
namespace {
const char* const VIP_FILE = "vip_members.txt";
const std::array<const char*, 3> STATE_FILES = {
    "parking_state.txt", "history.txt", "clock.txt"
};

void printUsage(const char* program) {
    std::cout << "Usage: " << program << " [--data-dir DIRECTORY]\n"
              << "       " << program << " --help\n";
}

// Read an existing file, reporting errors instead of silently losing data.
bool readRequired(const fs::path& path, std::vector<std::string>& lines) {
    if (!readLines(path.string(), lines)) {
        std::cerr << "Unable to read " << path << '\n';
        return false;
    }
    return true;
}

bool existsChecked(const fs::path& path, bool& exists) {
    std::error_code error;
    exists = fs::exists(path, error);
    if (error) {
        std::cerr << "Cannot inspect " << path << ": " << error.message() << '\n';
        return false;
    }
    return true;
}

void removeTemporaryFiles(const std::array<fs::path, 3>& paths) {
    for (const auto& path : paths) {
        if (path.empty()) continue;
        std::error_code ignored;
        fs::remove(path, ignored);
    }
}
} // namespace
bool loadApplication(ParkingLot& lot, const AppConfig& config) {
    const fs::path directory(config.dataDir);
    std::vector<std::string> vipLines;
    const fs::path vipPath = directory / VIP_FILE;
    bool vipExists = false;
    if (!existsChecked(vipPath, vipExists)) return false;
    if (vipExists && !readRequired(vipPath, vipLines)) return false;
    if (!vipExists) {
        std::cout << "No VIP registry found; using an empty registry.\n";
    }

    std::string error;
    if (!lot.loadVipMembers(vipLines, error)) {
        std::cerr << "Invalid VIP registry: " << error << '\n';
        return false;
    }

    StateFiles state;
    std::array<std::vector<std::string>*, 3> records = {
        &state.parking, &state.history, &state.clock
    };
    int found = 0;
    for (std::size_t i = 0; i < STATE_FILES.size(); ++i) {
        bool present = false;
        if (!existsChecked(directory / STATE_FILES[i], present)) return false;
        if (present) ++found;
    }

    // All files absent means first run. A partial save is not a new lot.
    if (found == 0) {
        std::cout << "No previous state found. Starting an empty car park.\n";
        return true;
    }
    if (found != static_cast<int>(STATE_FILES.size())) {
        std::cerr << "Incomplete saved state; no files will be overwritten.\n";
        return false;
    }
    for (std::size_t i = 0; i < STATE_FILES.size(); ++i) {
        if (!readRequired(directory / STATE_FILES[i], *records[i])) return false;
    }
    if (!lot.restoreState(state.parking, state.history, state.clock, error)) {
        std::cerr << "Invalid saved state: " << error << '\n';
        return false;
    }
    std::cout << "Previous parking state restored.\n";
    return true;
}

bool saveApplication(const ParkingLot& lot, const AppConfig& config) {
    const fs::path directory(config.dataDir);
    std::error_code error;
    fs::create_directories(directory, error);
    if (error) {
        std::cerr << "Cannot create data directory: " << error.message() << '\n';
        return false;
    }

    StateFiles state;
    lot.exportState(state.parking, state.history, state.clock);
    const std::array<const std::vector<std::string>*, 3> records = {
        &state.parking, &state.history, &state.clock
    };
    std::array<fs::path, 3> temporary{};

    // Stage every file before replacing any existing save.
    for (std::size_t i = 0; i < STATE_FILES.size(); ++i) {
        const auto candidate = directory / (std::string(STATE_FILES[i]) + ".tmp");
        bool alreadyExists = false;
        if (!existsChecked(candidate, alreadyExists) || alreadyExists) {
            std::cerr << "Cannot use temporary save path " << candidate << '\n';
            removeTemporaryFiles(temporary);
            return false;
        }
        temporary[i] = candidate;
        if (!writeLines(temporary[i].string(), *records[i])) {
            std::cerr << "Failed to write " << temporary[i] << '\n';
            removeTemporaryFiles(temporary);
            return false;
        }
    }

    // On the Linux grading server, each rename replaces one file atomically.
    // This is not a transaction across all three files.
    for (std::size_t i = 0; i < STATE_FILES.size(); ++i) {
        fs::rename(temporary[i], directory / STATE_FILES[i], error);
        if (error) {
            std::cerr << "Save failed during replacement: " << error.message()
                      << ". Check all saved files before restarting.\n";
            removeTemporaryFiles(temporary);
            return false;
        }
    }
    return true;
}

int main(int argc, char* argv[]) {
    AppConfig config;
    if (argc == 2 && std::string(argv[1]) == "--help") {
        printUsage(argv[0]);
        return 0;
    }
    if (argc == 3 && std::string(argv[1]) == "--data-dir" &&
        std::string(argv[2]).size() > 0) {
        config.dataDir = argv[2];
    } else if (argc != 1) {
        printUsage(argv[0]);
        return 1;
    }

    try {
        ParkingLot lot;
        if (!loadApplication(lot, config)) return 1;
        runMenu(lot); // Returns on Save and Exit or end-of-input.
        if (!saveApplication(lot, config)) return 1;
        std::cout << "ParkWise state saved successfully. Goodbye!\n";
    } catch (const std::exception& error) {
        std::cerr << "ParkWise could not continue: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
