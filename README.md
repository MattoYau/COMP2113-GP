# COMP2113 Group Project (2026–2027, Semester 1)

> **Status:** In development — ParkWise (parking lot management system).

## Important dates
- **December 4, 2026:** Final project, documentation, and demo links due on Moodle.
- **December 5, 2026:** Individual self-evaluation and peer evaluation due.

## Team
| Member | GitHub username | Responsibility |
|---|---|---|
| Yau Ka Long Matto | MattoYau | Coordinator / integration |
| Lin Fung Kit | Akar1za | To be decided |
| Member 3 | To be filled | To be decided |

**Repository access:** Keep this repository **private**, and grant the teaching-team account `engg1340comp2113` access.

## Project proposal
**Topic:** Parking Lot Management — ParkWise.
**Core features:**
- 120 spaces in two zones: Regular 100 (10x10), VIP 20 (4x5)
- VIP checked against a plate list; VIP may fall back to the Regular zone
- FIFO waiting queue when a zone is full
- Simulated clock; fees computed from parking duration
- Persistent storage in data/*.txt

**Target:** A complete C++17 command-line application with a clear workflow and demonstrable correctness.

**Suggested options:** Parking Lot Management or Inventory & Sales Management. Record the final choice, core features, and scope here before development.

## Minimum technical requirements
- [ ] A genuinely non-syllabus C++ topic, implemented and explained
- [ ] Appropriate data structures
- [ ] Explicit dynamic memory management (e.g., smart pointers)
- [ ] Persistent file input/output, including restart verification
- [ ] Multiple .h and .cpp files with a main.cpp
- [ ] Modular functions and a working menu/operational flow
- [ ] Clean compilation on the CS Academy Ubuntu server

## How to collaborate
1. **Pick an Issue** and assign its owner. Confirm any shared interfaces before coding.
2. Clone the repo, update `main`, and create a new branch named `feature/<short-task-name>`.
3. Work on one small change; compile and test locally.
4. Commit with a descriptive message, push the branch, and open a pull request (PR) into `main`.
5. Another teammate reviews the PR, checks build/test evidence, and merges it.
6. Update `main` before starting the next task. Keep `main` stable.

More details: [CONTRIBUTING.md](CONTRIBUTING.md).

## Build instructions
**To be completed once the C++ files and Makefile are implemented.** Target the university Ubuntu server using `g++ -std=c++17 -pedantic-errors`. Provide exact `make` and run commands here.

## Required submission files
- C++ source and header files plus `Makefile`
- [LEARNING_MATERIALS.md](LEARNING_MATERIALS.md)
- [TESTING_REPORT.md](TESTING_REPORT.md)
- [AI_USAGE.md](AI_USAGE.md)
- This README, including team IDs, technical requirement mapping, build instructions, and video link

## Technical requirement mapping
| Requirement | Actual file/function | How demonstrated |
|---|---|---|
| Non-syllabus feature | TBD | TBD |
| Data structures | TBD | TBD |
| Dynamic memory | TBD | TBD |
| File I/O | TBD | TBD |
| Multi-file architecture | TBD | TBD |
| Modular operations | TBD | TBD |

## Video demo
**Link:** TBD (maximum 2 minutes; must show working features, persistence, and non-syllabus topic).

## Final hand-in
Submit **two links on Moodle**: (1) this GitHub repository and (2) the accessible demo video. Verify that the teaching team can access both.
