#include "parking.h"
#include "member.h"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <tuple>
#include <utility>

namespace {
constexpr int MAX_MINUTES = 10000000;
constexpr int VIP_REGISTRATION_FEE = 99;
const char* VERSION = "PARKWISE_V2";
const Zone ZONES[] = {Zone::Regular, Zone::Vip};

bool parseZone(const std::string& text, Zone& zone) {
    if (text == "REGULAR") zone = Zone::Regular;
    else if (text == "VIP") zone = Zone::Vip;
    else return false;
    return true;
}

bool atEnd(std::istringstream& in) {
    in >> std::ws;
    return in.eof();
}

bool validSpot(Zone zone, Spot spot) {
    return spot.row >= 0 && spot.col >= 0 &&
        spot.row < (zone == Zone::Vip ? ParkingLot::VIP_ROWS : ParkingLot::REGULAR_ROWS) &&
        spot.col < (zone == Zone::Vip ? ParkingLot::VIP_COLS : ParkingLot::REGULAR_COLS);
}

std::string location(Zone zone, Spot spot) {
    return ParkingLot::zoneName(zone) + " (row " + std::to_string(spot.row + 1)
        + ", column " + std::to_string(spot.col + 1) + ")";
}

// Common record fields for both active tickets and completed transactions.
bool readTicket(std::istringstream& in, Ticket& t, int clock) {
    std::string zone;
    int tier;
    if (!(in >> t.plate >> tier >> zone >> t.spot.row >> t.spot.col >> t.entryMinute >> t.vipFee))
        return false;
    if ((tier != 0 && tier != 1) || !parseZone(zone, t.zone)) return false;
    t.vip = tier == 1;
    return !t.plate.empty() && ParkingLot::normalizePlate(t.plate) == t.plate &&
        (t.vip || t.zone == Zone::Regular) && validSpot(t.zone, t.spot) &&
        t.entryMinute >= 0 && t.entryMinute <= clock &&
        (t.vipFee == 0 || (t.vip && t.vipFee == VIP_REGISTRATION_FEE));
}

std::string ticketRecord(const Ticket& t) {
    std::ostringstream out;
    out << t.plate << ' ' << t.vip << ' ' << ParkingLot::zoneName(t.zone) << ' '
        << t.spot.row << ' ' << t.spot.col << ' ' << t.entryMinute << ' ' << t.vipFee;
    return out.str();
}
} // namespace

std::string ParkingLot::normalizePlate(const std::string& input) {
    const auto first = input.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    std::string plate = input.substr(first, input.find_last_not_of(" \t\r\n") - first + 1);
    if (plate.size() > 16) return "";
    for (char& c : plate) {
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9'))) return "";
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return plate;
}

std::string ParkingLot::zoneName(Zone zone) {
    return zone == Zone::Vip ? "VIP" : "REGULAR";
}

FreeSpotPool& ParkingLot::pool(Zone zone) {
    return zone == Zone::Vip ? vip_ : regular_;
}
const FreeSpotPool& ParkingLot::pool(Zone zone) const {
    return zone == Zone::Vip ? vip_ : regular_;
}
std::queue<WaitingVehicle>& ParkingLot::queue(Zone zone) {
    return zone == Zone::Vip ? vipQueue_ : regularQueue_;
}
const std::queue<WaitingVehicle>& ParkingLot::queue(Zone zone) const {
    return zone == Zone::Vip ? vipQueue_ : regularQueue_;
}

int ParkingLot::freeCount(Zone zone) const { return pool(zone).size(); }
int ParkingLot::queueSize(Zone zone) const { return static_cast<int>(queue(zone).size()); }
bool ParkingLot::isVip(const std::string& plate) const {
    return vipMembers_.count(normalizePlate(plate)) != 0;
}

std::vector<Ticket> ParkingLot::getTickets() const {
    std::vector<Ticket> result;
    for (const auto& item : tickets_) result.push_back(*item.second);
    return result;
}

std::vector<WaitingVehicle> ParkingLot::getQueue(Zone zone) const {
    auto copy = queue(zone);
    std::vector<WaitingVehicle> result;
    while (!copy.empty()) {
        result.push_back(copy.front());
        copy.pop();
    }
    return result;
}

bool ParkingLot::contains(const std::string& plate) const {
    if (tickets_.count(plate)) return true;
    for (Zone zone : ZONES)
        for (const auto& vehicle : getQueue(zone))
            if (vehicle.plate == plate) return true;
    return false;
}

double ParkingLot::calculateFee(bool vip, int minutes) {
    RegularMember regular;
    VipMember premium;
    const Member& policy = vip ? static_cast<const Member&>(premium) : regular;
    return policy.calcFee(minutes);
}

std::string ParkingLot::admit(const WaitingVehicle& vehicle, Zone zone) {
    Spot spot;
    if (!pool(zone).take(spot)) return "Gate closed: zone full.";
    // Complete registration only when admitted; the same path serves both queues.
    const bool newVip = vehicle.pendingRegistration && !isVip(vehicle.plate);
    const int fee = newVip ? VIP_REGISTRATION_FEE : 0;
    tickets_.emplace(vehicle.plate, std::make_unique<Ticket>(
        Ticket{vehicle.plate, vehicle.vip, zone, spot, clock_, fee}));
    std::string message = "Gate opened: " + vehicle.plate + " parked at " + location(zone, spot) + ".";
    if (newVip) {
        vipMembers_.insert(vehicle.plate);
        message += "\nVIP registered: " + vehicle.plate + " | HK$99 due at checkout.";
    }
    return message;
}

std::string ParkingLot::checkIn(const std::string& input, bool registerVip) {
    std::string plate = normalizePlate(input);
    if (plate.empty()) return "Invalid licence plate (1-16 letters/digits).";
    if (contains(plate)) return "Entry denied: vehicle already parked or waiting.";
    const bool alreadyVip = isVip(plate);
    WaitingVehicle vehicle{plate, alreadyVip || registerVip, registerVip && !alreadyVip};
    if (canUseVipZone(vehicle.vip) && !vip_.empty()) return admit(vehicle, Zone::Vip);
    if (!regular_.empty()) return admit(vehicle, Zone::Regular);

    // VIP picks the shorter queue; ties favour VIP. Regular users cannot enter it.
    Zone target = vehicle.vip && vipQueue_.size() <= regularQueue_.size()
        ? Zone::Vip : Zone::Regular;
    queue(target).push(vehicle);
    return "Gate closed: " + plate + " joined " + zoneName(target) +
        " queue at position " + std::to_string(queueSize(target)) + "." +
        (vehicle.pendingRegistration ? "\nVIP registration pending until admission." : "");
}

std::string ParkingLot::checkOut(const std::string& input) {
    const auto it = tickets_.find(normalizePlate(input));
    if (it == tickets_.end()) return "Exit denied: no parked vehicle with that plate.";
    Ticket ticket = *it->second;
    int minutes = clock_ - ticket.entryMinute;
    double fee = calculateFee(ticket.vip, minutes) + ticket.vipFee;
    history_.push_back({ticket, clock_, fee});
    tickets_.erase(it); // releases dynamically allocated ticket
    pool(ticket.zone).put(ticket.spot);
    std::string message = "Exit gate opened: " + ticket.plate + ", " +
        std::to_string(minutes) + " minutes, HK$" + std::to_string(static_cast<int>(fee)) + ".";
    if (ticket.vipFee != 0)
        message += "\nIncludes VIP registration HK$" + std::to_string(ticket.vipFee) + ".";
    // Only the released zone admits one waiting car, in FIFO order.
    auto& line = queue(ticket.zone);
    if (!line.empty()) {
        message += "\n" + admit(line.front(), ticket.zone);
        line.pop();
    }
    return message;
}

std::string ParkingLot::advanceTime(int minutes) {
    if (minutes <= 0 || minutes > MAX_MINUTES - clock_)
        return "Invalid time increment.";
    clock_ += minutes;
    return "Time advanced to minute " + std::to_string(clock_) + ".";
}

std::string ParkingLot::searchVehicle(const std::string& input) const {
    std::string plate = normalizePlate(input);
    if (plate.empty()) return "Invalid licence plate.";
    auto it = tickets_.find(plate);
    if (it != tickets_.end())
        return plate + " parked at " + location(it->second->zone, it->second->spot) + ".";
    for (Zone zone : ZONES) {
        int position = 0;
        for (const auto& vehicle : getQueue(zone)) {
            ++position;
            if (vehicle.plate == plate) return plate + " waiting in " + zoneName(zone) +
                " queue, position " + std::to_string(position) + ".";
        }
    }
    return "Vehicle not found.";
}

bool ParkingLot::loadVipMembers(const std::vector<std::string>& lines, std::string& error) {
    std::set<std::string> members;
    for (const auto& line : lines) {
        if (line.find_first_not_of(" \t\r\n") == std::string::npos) continue;
        std::string plate = normalizePlate(line);
        if (plate.empty()) { error = "Invalid VIP plate: " + line; return false; }
        members.insert(plate);
    }
    vipMembers_ = std::move(members);
    error.clear();
    return true;
}

void ParkingLot::exportState(std::vector<std::string>& parking,
                             std::vector<std::string>& history,
                             std::vector<std::string>& clock) const {
    parking = {VERSION};
    history = {VERSION};
    clock = {std::to_string(clock_)};
    // Membership records survive even after all associated tickets have left.
    for (const auto& plate : vipMembers_) parking.push_back("M " + plate);
    for (const auto& item : tickets_) parking.push_back("P " + ticketRecord(*item.second));
    for (Zone zone : ZONES) {
        for (const auto& vehicle : getQueue(zone))
            parking.push_back("Q " + vehicle.plate + " " + (vehicle.vip ? "1 " : "0 ") +
                              zoneName(zone) + " " + (vehicle.pendingRegistration ? "1" : "0"));
        // Preserve even the order of free spots across save and reload.
        for (Spot spot : pool(zone).list())
            parking.push_back("F " + zoneName(zone) + " " + std::to_string(spot.row) +
                              " " + std::to_string(spot.col));
    }
    for (const auto& tx : history_)
        history.push_back("T " + ticketRecord(tx.ticket) + " " + std::to_string(tx.exitMinute)
                          + " " + std::to_string(static_cast<int>(tx.fee)));
}

bool ParkingLot::restoreState(const std::vector<std::string>& parking,
                              const std::vector<std::string>& history,
                              const std::vector<std::string>& clock,
                              std::string& error) {
    // Rebuild into a temporary lot. Failed validation leaves the original untouched.
    ParkingLot next;
    next.vipMembers_ = vipMembers_;
    error = "Invalid clock or state version.";
    if (clock.size() != 1 || parking.empty() || history.empty() ||
        parking.front() != VERSION || history.front() != VERSION) return false;
    std::istringstream time(clock.front());
    if (!(time >> next.clock_) || !atEnd(time) || next.clock_ < 0 ||
        next.clock_ > MAX_MINUTES) return false;

    std::set<std::string> plates, savedMembers, chargedMembers;
    std::set<std::tuple<Zone, int, int>> slots;
    for (Zone zone : ZONES) {
        Spot unused;
        while (next.pool(zone).take(unused)) {}
    }
    for (std::size_t i = 1; i < parking.size(); ++i) {
        error = "Invalid parking record at line " + std::to_string(i + 1);
        std::istringstream in(parking[i]);
        std::string kind;
        if (!(in >> kind)) return false;
        if (kind == "M") {
            std::string plate;
            if (!(in >> plate) || !atEnd(in) || normalizePlate(plate) != plate ||
                !savedMembers.insert(plate).second) return false;
            next.vipMembers_.insert(plate);
        } else if (kind == "P") {
            Ticket t;
            if (!readTicket(in, t, next.clock_) || !atEnd(in) ||
                !plates.insert(t.plate).second ||
                !slots.emplace(t.zone, t.spot.row, t.spot.col).second) return false;
            next.tickets_.emplace(t.plate, std::make_unique<Ticket>(t));
        } else if (kind == "Q") {
            WaitingVehicle v;
            int tier, pending;
            std::string zoneText;
            Zone zone;
            if (!(in >> v.plate >> tier >> zoneText >> pending) || !atEnd(in) ||
                !parseZone(zoneText, zone) || (tier != 0 && tier != 1) ||
                (pending != 0 && pending != 1) || (tier == 0 && (pending || zone == Zone::Vip)) ||
                normalizePlate(v.plate) != v.plate || !plates.insert(v.plate).second) return false;
            v.vip = tier == 1;
            v.pendingRegistration = pending == 1;
            next.queue(zone).push(v);
        } else if (kind == "F") {
            Zone zone;
            std::string zoneText;
            Spot spot;
            if (!(in >> zoneText >> spot.row >> spot.col) || !atEnd(in) ||
                !parseZone(zoneText, zone) || !validSpot(zone, spot) ||
                !slots.emplace(zone, spot.row, spot.col).second) return false;
            next.pool(zone).put(spot);
        } else return false;
    }
    error = "Invalid capacity or waiting queue.";
    if (slots.size() != REGULAR_ROWS * REGULAR_COLS + VIP_ROWS * VIP_COLS) return false;
    for (Zone zone : ZONES)
        if (!next.queue(zone).empty() && !next.pool(zone).empty()) return false;

    // Check registry and one-time charges independently of record order.
    error = "Invalid VIP membership or registration charge.";
    for (const auto& item : next.tickets_) {
        const Ticket& t = *item.second;
        if (t.vip && !savedMembers.count(t.plate)) return false;
        if (t.vipFee && !chargedMembers.insert(t.plate).second) return false;
    }
    for (Zone zone : ZONES)
        for (const auto& v : next.getQueue(zone))
            if (v.vip && !v.pendingRegistration && !savedMembers.count(v.plate)) return false;

    for (std::size_t i = 1; i < history.size(); ++i) {
        error = "Invalid history record at line " + std::to_string(i + 1);
        std::istringstream in(history[i]);
        std::string kind;
        Transaction tx;
        int fee;
        if (!(in >> kind) || kind != "T" || !readTicket(in, tx.ticket, next.clock_) ||
            !(in >> tx.exitMinute >> fee) || !atEnd(in) ||
            tx.exitMinute < tx.ticket.entryMinute || tx.exitMinute > next.clock_ ||
            (!next.history_.empty() && tx.exitMinute < next.history_.back().exitMinute))
            return false;
        tx.fee = calculateFee(tx.ticket.vip, tx.exitMinute - tx.ticket.entryMinute) + tx.ticket.vipFee;
        if (fee != tx.fee || (tx.ticket.vip && !savedMembers.count(tx.ticket.plate)) ||
            (tx.ticket.vipFee && !chargedMembers.insert(tx.ticket.plate).second)) return false;
        next.history_.push_back(tx);
    }
    *this = std::move(next);
    error.clear();
    return true;
}
