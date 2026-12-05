# ParkWise — Smart Parking Lot Management System

**COMP2113 Programming Technologies | Group Project | 2026–2027, Semester 1**

ParkWise is a terminal-based C++ application that simulates the operation of a 120-space car park. It assigns parking spaces according to membership eligibility and availability, manages waiting vehicles, registers VIP members, calculates parking charges and records completed transactions. A simulated clock and persistent storage allow the operator to reproduce parking scenarios and resume an earlier session without losing the car park's state.

## Team Members

| Name | University ID | GitHub | Primary contributions |
| --- | --- | --- | --- |
| Yau Ka Long Matto | 3036467448 | [MattoYau](https://github.com/MattoYau) | Project coordination, main program, parking logic, storage, UI and integration |
| Lin Fung Kit | 3036525123 | [Akar1za](https://github.com/Akar1za) | Shared types, membership pricing, free-space pool and module design |

> Confirm the final official group roster and university IDs before submission. Include any additional officially registered member as required by the teaching team.

## Features and Coding Requirements

| COMP2113 requirement | How it is implemented |
| --- | --- |
| Non-syllabus topic: Smart pointers and RAII | [parking.h](parking.h) stores active tickets as `std::unique_ptr<Ticket>` in a map. In [parking.cpp](parking.cpp), `admit()` allocates tickets with `std::make_unique`, `checkOut()` erases them, and `restoreState()` transfers a validated state using `std::move`. |
| Non-syllabus topic: Object-oriented polymorphism | [member.h](member.h) defines the abstract `Member` base class, with `RegularMember` and `VipMember` derived classes. [member.cpp](member.cpp) defines their respective pricing rules. `ParkingLot::calculateFee()` invokes the virtual `calcFee()` method through a base-class reference. |
| Data structures | `Ticket`, `WaitingVehicle`, `Transaction` and `Spot` represent system records. A `std::map` indexes active tickets by plate; `std::queue` implements FIFO waiting lines; `std::vector` stores free spaces and transactions; `std::set` stores VIP plates and checks duplicate records. |
| Dynamic memory management | Entry creates a dynamically allocated ticket with `std::make_unique`. Erasing its owning smart pointer on departure automatically releases the memory, avoiding manually paired `new` and `delete` calls. |
| File input/output | [storage.cpp](storage.cpp) implements text-file reading, writing and validation. [main.cpp](main.cpp) loads records on startup and stages updated state before saving on exit. |
| Multiple source files | Source and header files separate shared types, membership pricing, free-space management, parking logic, storage, UI and application coordination. The Makefile manages compilation. |
| Modular operations and interface | `runMenu()` handles terminal interaction. `checkIn()`, `checkOut()`, `advanceTime()`, `searchVehicle()`, `printMap()`, `printQueues()` and `printReport()` provide distinct operations. |
| Design for testability | A deterministic simulated clock, fixed parking dimensions, predictable free-space selection and text commands make tests reproducible without random arrivals or real-time waiting. |

The two primary self-learned C++ topics are further explained in [LEARNING_MATERIALS.md](LEARNING_MATERIALS.md).

## Libraries and Dependencies

ParkWise uses the C++17 standard library, including `<memory>`, `<map>`, `<queue>`, `<set>`, `<vector>`, `<filesystem>`, `<fstream>`, `<sstream>` and `<iomanip>`.

No external libraries, services, camera hardware or root installation are required.

## Build and Run

**Requirements:** A C++17-compatible g++ compiler and GNU Make on Ubuntu (CS Academy server).

From the repository root, build and run:

```bash
make
./main
```

Remove generated build files:

```bash
make clean
```

Alternatively, compile directly using the required C++ standard:

```bash
g++ -std=c++17 -pedantic-errors -Wall -Wextra *.cpp -o main
./main
```

By default, persistent records are stored in the `data/` directory. To use a different dataset:

```bash
./main --data-dir demo_data
```

Use `./main --help` to see the available command-line options.

## Main Flow

1. Load the VIP licence plate registry and previously saved parking state.
2. Accept an operational command through the terminal menu.
3. On arrival, determine the vehicle's membership and allocate an eligible space or place it in a waiting queue.
4. Advance the simulated clock to represent elapsed parking time.
5. On departure, calculate the charge, record the transaction and release the space. If a vehicle is waiting in that zone's queue, admit it automatically.
6. Inspect the map, search for vehicles, review queues or view transactions as needed.
7. Save the current state and close the program using `EXIT`.

## Terminal Commands

Commands are case-insensitive. Licence plates consist of 1–16 letters or digits and are normalised to uppercase.

| Command | Purpose |
| --- | --- |
| `AB1234 IN` | Check in an arriving vehicle |
| `AB1234 IN VIP` | Request VIP registration on admission (HK$99 once) |
| `AB1234 OUT` | Check out a parked vehicle and calculate its fee |
| `WAIT 60` | Advance the simulated clock by 60 minutes |
| `FIND AB1234` | Find a parked or waiting vehicle |
| `MAP` | Display both parking zones and remaining capacity |
| `QUEUES` | Display waiting vehicles in FIFO order |
| `REPORT` | Display completed transactions and revenue |
| `HELP` | Display the command menu |
| `EXIT` | Save state and exit |

The alternative gate syntax `IN AB1234`, `IN AB1234 VIP` and `OUT AB1234` is also supported. End-of-input returns from the menu and triggers saving.

## Parking Zones and Allocation

| Zone | Layout | Capacity | Eligible members |
| --- | --- | ---: | --- |
| Regular | 10 rows × 10 columns | 100 | Regular and VIP |
| VIP | 4 rows × 5 columns | 20 | VIP only |
| **Total** | | **120** | |

Regular members may only use the regular zone. VIP members are assigned a VIP space first and may use a regular space if the VIP zone is full. The free-space pool assigns concrete coordinates, which are presented as one-based row and column numbers.

The entrance gate admits a vehicle only when an eligible space is available. Waiting vehicles do not occupy parking spaces. Invalid licence plates and duplicate parked or queued vehicles are rejected.

### Waiting Queues

ParkWise maintains one first-in, first-out (FIFO) queue per zone.

- A regular member joins the regular queue when the regular zone is full, regardless of VIP availability.
- A VIP member joins the shorter queue when both zones are full. Equal queue lengths favour the VIP queue.
- When a vehicle departs, exactly one waiting vehicle from that zone is automatically admitted if the queue is non-empty.
- Vehicles do not switch queues. Parking duration begins when a vehicle is admitted, not when it joins a queue.
- A newly requested VIP registration is retained while waiting. The registration becomes effective only upon admission. The queue display marks such requests as pending.

## Membership and Parking Fees

Membership is determined using a licence plate registry. A regular vehicle can request VIP registration using `AB1234 IN VIP`. The fee depends on membership, not the physical zone occupied. Upon admission, a new VIP member incurs a one-time HK$99 registration charge that is settled with the first parking bill; existing VIP members are not charged again. Membership remains valid after departure and restart. A pending request in a queue is not a completed registration.

| Membership | Pricing rule |
| --- | --- |
| Regular | HK$20 per started hour, minimum one hour |
| VIP | First 30 minutes free, then HK$10 per started hour |

| Parking duration | Regular fee (HK$) | VIP fee (HK$) |
| ---: | ---: | ---: |
| 0 minutes | 20 | 0 |
| 30 minutes | 20 | 0 |
| 31 minutes | 20 | 10 |
| 60 minutes | 20 | 10 |
| 61 minutes | 40 | 10 |
| 90 minutes | 40 | 10 |
| 91 minutes | 40 | 20 |
| 120 minutes | 40 | 20 |

The table lists parking fees only; add HK$99 for a newly registered VIP member’s first bill. For example, a new VIP staying 90 minutes owes HK$109, while an existing VIP staying 90 minutes owes HK$10. A VIP parked in the regular zone retains VIP pricing. The membership class hierarchy encapsulates the two parking fee policies.

The clock starts at minute 0 in a new session and advances only through a valid `WAIT` command. It is restored after restarting, and no real-world waiting is needed. Parking charges and licence plate detection are simulated; the application does not process real payments or camera images.

## Parking Map, Vehicle Search and Reports

The `MAP` command renders both zones using active tickets rather than maintaining a separate stored grid.

| Symbol | Meaning |
| --- | --- |
| `.` | Available space |
| `R` | Space occupied by a regular member |
| `V` | Space occupied by a VIP member |

Each zone shows its occupied and available space counts. `FIND` returns a vehicle's parking location or queue position. The command prompt displays the simulated minute and remaining capacity.

After departure, the receipt displays the total fee, duration, member tier and zone, and identifies any registration charge. `REPORT` shows the licence plate, tier, zone, entry and exit times, duration, parking fee, VIP registration charge and total fee for each completed transaction. The report summarises regular, VIP, registration (included within VIP revenue) and overall revenue.

## Persistent Data

Four plain-text files are used in the selected data directory.

| File | Contents |
| --- | --- |
| `vip_members.txt` | Optional initial registry: one VIP licence plate per line |
| `parking_state.txt` | Active tickets, available spaces, both queues and pending registrations, and the persistent VIP registry |
| `history.txt` | Completed transactions, parking fees and registration charges |
| `clock.txt` | Current simulated minute |

If all three state files are absent, the system starts with an empty car park. A missing initial VIP registry means there are no preconfigured VIP members; memberships saved in the parking state are still restored. If only part of the saved state exists or a record is invalid, startup fails rather than silently resetting the parking data.

Restoration validates coordinates, capacity, duplicate plates, queue eligibility, fixed registration charges, membership records and transaction fees. The system constructs a temporary parking state before replacing its current one. Storage handles line endings and stream errors separately from parking logic.

Saved records use the version marker `PARKWISE_V2`. Earlier V1 saves are rejected without overwriting them; use a fresh data directory for V2 and retain existing files as backups. No automatic conversion is provided.

On exit, updated state files are staged at temporary paths before replacement. Individual replacements are atomic on the target Linux environment; the three-file save is not a single atomic transaction.

## Example Session

To try the program with a new VIP registration without affecting an existing dataset:

```bash
demo_dir=$(mktemp -d)
./main --data-dir "$demo_dir"
```

Enter the following commands:

```text
AB1234 IN
VIP1 IN VIP
MAP
WAIT 61
FIND AB1234
AB1234 OUT
VIP1 OUT
REPORT
EXIT
```

The regular vehicle is assigned a regular space and the VIP vehicle is assigned a VIP space. After 61 minutes, their charges are HK$40 and HK$109 respectively (HK$10 parking plus HK$99 registration). The report displays two completed transactions and total revenue of HK$149.

Start the program again with the same directory:

```bash
./main --data-dir "$demo_dir"
```

Use `REPORT` to inspect the restored transactions. Enter `VIP1 IN` to confirm that the vehicle is recognised as VIP without requesting registration again. An immediate checkout has a charge of HK$0. Use `EXIT` to close the program.

## Source Layout

| File | Purpose |
| --- | --- |
| [type.h](type.h) | Shared zone enumeration and spot coordinates |
| [member.h](member.h), [member.cpp](member.cpp) | Abstract membership interface and derived pricing policies |
| [freepool.h](freepool.h), [freepool.cpp](freepool.cpp) | Available space management for each zone |
| [parking.h](parking.h), [parking.cpp](parking.cpp) | Active tickets, VIP registry and registration, allocation, gate control, queues, fees, clock, history and state conversion |
| [storage.h](storage.h), [storage.cpp](storage.cpp) | Generic text-file reading, writing, validation and string utilities |
| [ui.h](ui.h), [ui.cpp](ui.cpp) | Command menu, input parsing, parking map, queue display, receipts and reports |
| [main.h](main.h), [main.cpp](main.cpp) | Application configuration, startup, persistence coordination and entry point |
| [Makefile](Makefile) | C++17 build and clean rules |

The main program connects the interface and storage. The parking manager depends on the free-space and membership modules, whereas storage operates only on plain text.

## Project Documentation

- [LEARNING_MATERIALS.md](LEARNING_MATERIALS.md) — Self-learned C++ concepts, application examples and technical explanations.
- [TESTING_REPORT.md](TESTING_REPORT.md) — Testing methodology, boundary conditions, invalid inputs and persistence verification.
- [AI_USAGE.md](AI_USAGE.md) — AI tools, prompt history, workflow and verification of AI-assisted development.

## Video Demonstration

**Video link:** [Insert accessible video URL before submission]

The demonstration is limited to two minutes and showcases parking operations, the terminal interface, membership pricing, queues, file persistence and non-syllabus C++ features.

For Moodle submission, provide this [GitHub repository](https://github.com/MattoYau/COMP2113-GP) and the accessible video link. The repository must remain private, with access granted to the teaching-team account `engg1340comp2113`.
