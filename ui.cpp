#include "ui.h"
#include "parking.h"
#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
std::string upper(std::string text) {
    for (char& c : text)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return text;
}

const char* tierName(bool vip) {
    return vip ? "VIP" : "Regular";
}

void printMenu() {
    std::cout << "\n========== PARKWISE | SMART PARKING ==========\n"
              << "GATE        AB1234 IN     Vehicle arrival\n"
              << "            AB1234 IN VIP Register VIP on admission (HK$99 once)\n"
              << "            AB1234 OUT    Vehicle departure\n"
              << "TIME        WAIT 60       Advance clock (minutes)\n"
              << "LOOKUP      FIND AB1234   Find parked/queued vehicle\n"
              << "OVERVIEW    MAP           Parking layout and capacity\n"
              << "            QUEUES        Waiting vehicles in FIFO order\n"
              << "            REPORT        Transactions and revenue\n"
              << "SYSTEM      HELP          Show this menu\n"
              << "            EXIT          Save and exit\n"
              << "---------------------------------------------\n"
              << "Regular: HK$20/started hour (minimum 1 hour)\n"
              << "VIP: first 30 min free, then HK$10/started hour\n"
              << "New VIP registration: HK$99, due with the first parking bill.\n"
              << "Alternative gate syntax: IN AB1234 or OUT AB1234\n"
              << "Commands and plates are case-insensitive.\n";
}

// Construct a temporary grid from actual tickets, not a second stored map.
void printZone(const ParkingLot& lot, Zone zone, int rows, int cols,
               const std::vector<Ticket>& tickets) {
    std::vector<std::string> grid(rows, std::string(cols, '.'));
    for (const auto& ticket : tickets)
        if (ticket.zone == zone)
            grid[ticket.spot.row][ticket.spot.col] = ticket.vip ? 'V' : 'R';

    int capacity = rows * cols;
    int free = lot.freeCount(zone);
    std::cout << "\n" << ParkingLot::zoneName(zone)
              << " ZONE | Occupied " << capacity - free << '/' << capacity
              << " | Free " << free << '\n' << "     ";
    for (int c = 1; c <= cols; ++c) std::cout << std::setw(3) << c;
    std::cout << '\n';
    for (int r = 0; r < rows; ++r) {
        std::cout << "  " << std::setw(2) << r + 1 << ' ';
        for (char cell : grid[r]) std::cout << std::setw(3) << cell;
        std::cout << '\n';
    }
}

void printMap(const ParkingLot& lot) {
    auto tickets = lot.getTickets();
    printZone(lot, Zone::Regular, ParkingLot::REGULAR_ROWS,
              ParkingLot::REGULAR_COLS, tickets);
    printZone(lot, Zone::Vip, ParkingLot::VIP_ROWS,
              ParkingLot::VIP_COLS, tickets);
    std::cout << "\nLegend: . = available | R = regular member | V = VIP member\n";
}

void printQueues(const ParkingLot& lot) {
    for (Zone zone : {Zone::Regular, Zone::Vip}) {
        auto vehicles = lot.getQueue(zone);
        std::cout << "\n" << ParkingLot::zoneName(zone) << " QUEUE ("
                  << vehicles.size() << " waiting)\n";
        if (vehicles.empty()) std::cout << "  No vehicles waiting.\n";
        for (std::size_t i = 0; i < vehicles.size(); ++i)
            std::cout << "  " << i + 1 << ". " << vehicles[i].plate
                      << " [" << tierName(vehicles[i].vip)
                      << (vehicles[i].pendingRegistration ? ", registration pending" : "") << "]\n";
    }
}

void printReport(const ParkingLot& lot) {
    const auto& history = lot.getHistory();
    double regularRevenue = 0, vipRevenue = 0, registrationRevenue = 0;
    std::ostringstream out;
    out << "\n========== TRANSACTION REPORT ==========\n"
        << std::left << std::setw(18) << "Plate" << std::setw(10) << "Tier"
        << std::setw(10) << "Zone" << std::right << std::setw(10) << "Entry"
        << std::setw(10) << "Exit" << std::setw(10) << "Minutes"
        << std::setw(12) << "Parking" << std::setw(12) << "VIP signup"
        << std::setw(12) << "Total HK$" << '\n' << std::string(104, '-') << '\n';
    out << std::fixed << std::setprecision(2);
    for (const auto& tx : history) {
        const auto& t = tx.ticket;
        if (t.vip) vipRevenue += tx.fee;
        else regularRevenue += tx.fee;
        registrationRevenue += t.vipFee;
        out << std::left << std::setw(18) << t.plate
            << std::setw(10) << tierName(t.vip) << std::setw(10) << ParkingLot::zoneName(t.zone)
            << std::right << std::setw(10) << t.entryMinute << std::setw(10) << tx.exitMinute
            << std::setw(10) << tx.exitMinute - t.entryMinute
            << std::setw(12) << tx.fee - t.vipFee << std::setw(12) << t.vipFee
            << std::setw(12) << tx.fee << '\n';
    }
    if (history.empty()) out << "No completed transactions.\n";
    out << "\nCompleted transactions: " << history.size()
        << "\nRegular revenue: HK$" << regularRevenue
        << "\nVIP revenue:     HK$" << vipRevenue
        << "\n  Including VIP registration: HK$" << registrationRevenue
        << "\nTotal revenue:   HK$" << regularRevenue + vipRevenue << '\n';
    std::cout << out.str();
}

// Parse exactly one positive integer; reject decimals, overflow and junk.
bool parseMinutes(const std::string& text, int& minutes) {
    std::istringstream input(text);
    return (input >> minutes) && minutes > 0 && input.eof();
}

void gate(ParkingLot& lot, const std::string& plate, bool entering, bool registerVip = false) {
    if (entering) {
        if (!ParkingLot::normalizePlate(plate).empty())
            std::cout << "Detected membership: " << tierName(lot.isVip(plate)) << '\n';
        std::cout << lot.checkIn(plate, registerVip) << '\n';
    } else {
        std::size_t before = lot.getHistory().size();
        std::cout << lot.checkOut(plate) << '\n';
        if (lot.getHistory().size() > before) {
            const auto& t = lot.getHistory().back().ticket;
            std::cout << "Receipt | " << tierName(t.vip) << " member | "
                      << ParkingLot::zoneName(t.zone) << " zone\n";
        }
    }
}
} // namespace

void runMenu(ParkingLot& lot) {
    printMenu();
    std::string line;
    while (true) {
        std::cout << "\n[Minute " << lot.getCurrentTime()
                  << " | Free R:" << lot.freeCount(Zone::Regular)
                  << " V:" << lot.freeCount(Zone::Vip) << "] > " << std::flush;
        if (!std::getline(std::cin, line)) {
            std::cout << "\nEnd of input. Saving and exiting.\n";
            return;
        }

        std::istringstream input(upper(line));
        std::string first, second, third, extra;
        if (!(input >> first)) continue;
        if (!(input >> second)) {
            if (first == "EXIT") return;
            if (first == "HELP") printMenu();
            else if (first == "MAP") printMap(lot);
            else if (first == "QUEUES") printQueues(lot);
            else if (first == "REPORT") printReport(lot);
            else std::cout << "Unknown or incomplete command. Type HELP.\n";
        } else if (input >> third) {
            if (third == "VIP" && !(input >> extra) && (first == "IN" || second == "IN"))
                gate(lot, first == "IN" ? second : first, true, true);
            else std::cout << "Invalid arguments. Use AB1234 IN VIP or type HELP.\n";
        } else if (first == "WAIT") {
            int minutes = 0;
            if (parseMinutes(second, minutes))
                std::cout << lot.advanceTime(minutes) << '\n';
            else std::cout << "Invalid time: enter a positive whole number of minutes.\n";
        } else if (first == "FIND") {
            std::cout << lot.searchVehicle(second) << '\n';
        } else if (first == "IN" || first == "OUT") {
            // Verb-first form also permits plates named WAIT or FIND.
            gate(lot, second, first == "IN");
        } else if (second == "IN" || second == "OUT") {
            gate(lot, first, second == "IN");
        } else {
            std::cout << "Unknown command. Type HELP.\n";
        }
    }
}
