# AI Usage Declaration and Log

## 1. Tools and models
Record each AI tool, its actual model (when known), and which teammate used it. Do not invent model versions.
| Tool | Model | Used by | Used for |
|---|---|---|---|
| DeepSeek Harness (desktop client) | DeepSeek V4.1 Flash | Lin Fung Kit | Requirement analysis, design discussion, drafting and reviewing C++ code, explaining C++ features |
| ChatGPT Web Version | ChatGPT 6.2 | Yau Ka Long Matto | Explanation of Requirements, project breakdown, Debugging C++ code, suggestions of implementation of non-syllabus topics |

## 2. Complete prompt history
Store complete prompts and relevant outputs or links/records to complete interaction histories, organized chronologically. The assignment requires complete prompt history, not just selected examples.

| Date | Team member | Tool/model | Purpose | Prompt/history location | Result integrated? | Verification |
|---|---|---|---|---|---|---|
| 2026-12-02 | Lin Fung Kit | DeepSeek Harness (V4.1 Flash) | Review the first draft of the pricing module | **P:** I am building ParkWise, a command-line parking management system. 120 spaces in two zones, Regular 100 (10x10) and VIP 20 (4x5). Regular users only use the Regular zone; VIP users try VIP first and may fall back to Regular. Regular pay 20 HKD per started hour with a one-hour minimum; VIP get the first 30 minutes free then 10 HKD per started hour. Here is my member.cpp — does it satisfy the requirements? Please check for loopholes.<br>**O:** The fee arithmetic is correct for both tiers. Two problems: a Regular member with a negative duration still returns 20 HKD, because the one-hour minimum is applied before any negative check; and the module has no header, so no other file can call it. | Partly — formulas kept, the negative guard was deferred to the caller | Compiled the file and ran 15 boundary values (−60 … 1200); every non-negative case matched the specification |
| 2026-12-02 | Lin Fung Kit | DeepSeek Harness (V4.1 Flash) | Create `member.h` | **P:** I want to make a header for member. How do I do it, and what does a header actually do?<br>**O:** Declarations (semicolon, no body) belong in the .h; definitions belong in the .cpp; `#pragma once` stops double inclusion; the .cpp must include its own header first so the compiler checks that declaration and definition agree; `main()` belongs to the entry point, not to a module. | Yes — the file was split into `member.h` and `member.cpp` | `g++ -std=c++17 -pedantic-errors -Wall -Wextra -c member.cpp` produced no output; linking with a separate driver produced no duplicate `main` |
| 2026-12-02 | Lin Fung Kit | DeepSeek Harness (V4.1 Flash) | Understand abstract classes and pure virtual functions | **P:** I have already set up `member.h` and `member.cpp`, but I plan to use OOP polymorphism in this feature. Can you explain what an abstract base class and a pure virtual function are?<br>**O:** An abstract base class states which operations every subtype must provide without supplying them itself. A pure virtual function is declared with `= 0`, has no body, and must be implemented by every derived class. A class containing one cannot be instantiated. Calls through a base pointer are resolved from the object's dynamic type. | Yes — `calcFee` was refactored into a class hierarchy with `RegularMember` and `VipMember` | Re-ran the same boundary table after the refactor; the figures were identical (Regular 20/40/60/400, VIP 0/10/20/200), confirming the change altered structure and not behaviour |
| 2026-12-02 | Lin Fung Kit | DeepSeek Harness (V4.1 Flash) | Understand `virtual` and the virtual destructor | **P:** What is `virtual` for? And what does the line `virtual ~Member() = default;` do?<br>**O:** `virtual` makes the call resolved at run time from the object's actual type; without it the compiler picks the version from the pointer's declared type. A pure virtual function must also carry `virtual` — the compiler rejects `= 0` on a non-virtual function. `virtual ~Member()` makes the derived destructor run when an object is deleted through a base pointer. | Yes — both kept in `member.h` | Built a two-class demo: dispatch reached the derived override only when the function was virtual; deleting through a base pointer ran the derived destructor first only when the base destructor was virtual |
| 2026-12-03 | Lin Fung Kit | DeepSeek Harness (V4.1 Flash) | Review the first draft of the free-slot pool | **P:** I am writing the freepool module. Its job is to remember which slots in a zone are still free. Every slot has a row and column. At check-in the system takes one coordinate out of the pool; at check-out it puts it back. For now I keep one zone in a fixed array of 100 plus a counter. Here is my code — does it satisfy what I described?<br>**O:** It matches the stated requirements. Three gaps: taking from an empty pool decrements the counter below zero and reads out of bounds, which then permanently skews the count (take 101 times, return 100, and one slot is lost); the pool is a pair of globals so only one zone can exist; and `main()` sits inside the module with no header. | Partly — the design was replaced in the next interaction | Ran the draft: after 100 takes the count reached 0, one more take made it −1 and returned an out-of-range coordinate, and after 100 returns the count was 99 instead of 100 |
| 2026-12-03 | Lin Fung Kit | DeepSeek Harness (V4.1 Flash) | Support two zones of different sizes | **P:** I now want two car parks: one for VIP users (4x5) and one for everyone (10x10). Non-VIP users cannot enter the VIP car park. I have already built the one for everyone — how should I improve it so I can add a VIP-only one?<br>**O:** Turn the pool into a class: the constructor takes rows and columns and fills itself; `take()`, `put()`, `size()` and `empty()` become member functions; the storage becomes private so each object owns its own state. Two objects then give two independent pools, and the capacity is no longer hard-coded. | Yes — `FreeSpotPool` class with `take` / `put` / `size` / `empty` | Ran 18 checks on the class version: sizes 100 and 20, taking down to empty, a failed take leaving the count at 0, and two pools staying independent. 17 passed |
| 2026-12-03 | Lin Fung Kit | DeepSeek Harness (V4.1 Flash) | Point out that the pool could no longer be read from outside | **P:** I see you changed `free_` to private — doesn't that mean another file cannot use it? I do not agree with that. Is there another way to read the coordinates from another file?<br>**O:** Private prevents modification, not reading. Add a read-only accessor that returns `const std::vector<Spot>&`; callers can iterate over the free slots but cannot modify the container. If only a single question is needed, expose a targeted query such as `isFree(Spot)` instead. | Yes — `const std::vector<Spot>& list() const` was added | The accessor compiles and returns the internal vector; assigning through it is rejected by the compiler (`const` reference) |
| TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| TBD | TBD | TBD | TBD | TBD | TBD | TBD |

## 3. AI-assisted workflow
### Lin Fung Kit

Self-learning (rows 2, 3 and 4). We asked what a header is for, what an abstract base class is, and what virtual does. Each time we wrote a small program afterwards so we could see the behaviour ourselves before using it in the project.

Code development (rows 1, 5 and 6). For both modules we wrote the code first and then asked the AI to check it against our own description. The answer pointed out what was wrong and we decided what to change. The freepool first version was not repaired. When the two-zone requirement appeared we asked how the design should change, and wrote the class version from the requirement.

Debugging (rows 1 and 5). The two reviews found two problems we had not noticed: a negative duration was still charged to a Regular member, and taking a slot from an empty pool pushed the counter below zero. We then reproduced both by running the code.

We did not ask the AI to design our test cases. The durations we test with were taken from the pricing rules themselves (30/31, 60/61, 90/91 minutes), and the pool tests were written to cover the empty, full and two-pool cases.

(other members)



## 4. Human verification
Explain exactly how team members reviewed, compiled, ran, tested, corrected, or rejected AI-assisted suggestions.
### Lin Fung Kit

**Compiling.** Every file was built with `-std=c++17 -pedantic-errors -Wall -Wextra`. A warning was treated as a problem and fixed before we went on.
Fees. We ran calcFee on many durations and compared the results with values we worked out by hand from the rules. After the class refactor we ran the same durations again and the numbers were the same, so the refactor had not changed the fees.

Behaviour we could not read from the code. We wrote a small program with two classes and printed which calcFee ran, and which destructor ran on delete.

The pool. We ran it on purpose past empty and printed the counter. It went to −1 and afterwards came back to 99 instead of 100.

Read-only access. We tried to change a value through list(). The compiler rejected it, which showed the accessor is read-only.

Disagreeing with an answer. In row 7 we disagreed with making the storage private and asked for a way to read it.

(other members)

## 5. Critical reflection
Identify at least one concrete useful suggestion and one mistake/limitation discovered by human checking.

Lin Fung Kit

A useful suggestion.

member.h has a line we did not understand:
**virtual ~Member() = default;**
The AI explained that the two pricing rules are held as std::unique_ptr<Member>, so they are deleted through a Member* pointer. Without virtual on the destructor, only ~Member() runs and the derived part is never destroyed.

We tested it with two classes. With virtual the derived destructor ran when the object was deleted. Without it, only the base destructor ran.

The line stayed in the header. We can now say what it does.

A mistake found by checking. In row 7 the AI's design made the pool storage private and gave only take, put, size and empty. We pointed out that another file needs to read the free slots. The AI had treated "do not let others modify it" as "do not let others see it". The result was a const reference accessor, which allows reading and blocks writing.


> This file is a starter only. Every member must preserve their **real** AI interactions and document genuine verification.
