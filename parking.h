#ifndef PARKWISE_PARKING_H
#define PARKWISE_PARKING_H

#include "type.h"
#include "freepool.h"
#include <map>
#include <memory>
#include <queue>
#include <set>
#include <string>
#include <vector>

// Membership belongs to the vehicle, not to the zone it occupies.
struct Ticket {
    std::string plate;
    bool vip;
    Zone zone;
    Spot spot;
    int entryMinute;
    int vipFee = 0; // One-time registration charge, due at checkout.
};

struct WaitingVehicle {
    std::string plate;
    bool vip;
    bool pendingRegistration = false; // Completed only when admitted.
};

struct Transaction {
    Ticket ticket;
    int exitMinute;
    double fee;
};

// Owns the parking state. UI and storage do not modify its internals.
class ParkingLot {
public:
    static constexpr int REGULAR_ROWS = 10;
    static constexpr int REGULAR_COLS = 10;
    static constexpr int VIP_ROWS = 4;
    static constexpr int VIP_COLS = 5;

    ParkingLot() = default;

    // Gate operations return a message for the console UI.
    std::string checkIn(const std::string& plate, bool registerVip = false);
    std::string checkOut(const std::string& plate);
    std::string advanceTime(int minutes);
    std::string searchVehicle(const std::string& plate) const;

    // Read-only access for maps, statistics and receipts.
    int getCurrentTime() const { return clock_; }
    int freeCount(Zone zone) const;
    int queueSize(Zone zone) const;
    bool isVip(const std::string& plate) const;
    std::vector<Ticket> getTickets() const;
    std::vector<WaitingVehicle> getQueue(Zone zone) const;
    const std::vector<Transaction>& getHistory() const { return history_; }

    // Integration contract with main.cpp; storage handles raw text only.
    bool loadVipMembers(const std::vector<std::string>& lines,
                        std::string& error);
    bool restoreState(const std::vector<std::string>& parking,
                      const std::vector<std::string>& history,
                      const std::vector<std::string>& clock,
                      std::string& error);
    void exportState(std::vector<std::string>& parking,
                     std::vector<std::string>& history,
                     std::vector<std::string>& clock) const;

    // Returns an empty string for invalid input; coordinates are zero-based.
    static std::string normalizePlate(const std::string& plate);
    static std::string zoneName(Zone zone);

private:
    FreeSpotPool regular_{REGULAR_ROWS, REGULAR_COLS};
    FreeSpotPool vip_{VIP_ROWS, VIP_COLS};
    std::queue<WaitingVehicle> regularQueue_, vipQueue_;
    // Dynamic ticket ownership: automatic deletion on exit or destruction.
    std::map<std::string, std::unique_ptr<Ticket>> tickets_;
    std::set<std::string> vipMembers_;
    std::vector<Transaction> history_;
    int clock_ = 0;

    FreeSpotPool& pool(Zone zone);
    const FreeSpotPool& pool(Zone zone) const;
    std::queue<WaitingVehicle>& queue(Zone zone);
    const std::queue<WaitingVehicle>& queue(Zone zone) const;
    bool contains(const std::string& plate) const;
    std::string admit(const WaitingVehicle& vehicle, Zone zone);
    static double calculateFee(bool vip, int minutes);
};

#endif
