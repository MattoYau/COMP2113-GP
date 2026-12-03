# AI Usage Declaration and Log

## 1. Tools and models
Record each AI tool, its actual model (when known), and which teammate used it. Do not invent model versions.

## 2. Complete prompt history
Store complete prompts and relevant outputs or links/records to complete interaction histories, organized chronologically. The assignment requires complete prompt history, not just selected examples.

| Date | Team member | Tool/model | Purpose | Prompt/history location | Result integrated? | Verification |
|---|---|---|---|---|---|---|
| TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| 2026-12-02 | Alan Lin Fung Kit | DeepSeek Harness (V4.1 Flash) | Review the first draft of the pricing module | **P:** I am building ParkWise, a command-line parking management system. 120 spaces in two zones, Regular 100 (10x10) and VIP 20 (4x5). Regular users only use the Regular zone; VIP users try VIP first and may fall back to Regular. Regular pay 20 HKD per started hour with a one-hour minimum; VIP get the first 30 minutes free then 10 HKD per started hour. Here is my member.cpp — does it satisfy the requirements? Please check for loopholes.<br>**O:** The fee arithmetic is correct for both tiers. Two problems: a Regular member with a negative duration still returns 20 HKD, because the one-hour minimum is applied before any negative check; and the module has no header, so no other file can call it. | Partly — formulas kept, the negative guard was deferred to the caller | Compiled the file and ran 15 boundary values (−60 … 1200); every non-negative case matched the specification |
## 3. AI-assisted workflow
Explain where AI helped with self-learning, code development/debugging, test design, or documentation.

## 4. Human verification
Explain exactly how team members reviewed, compiled, ran, tested, corrected, or rejected AI-assisted suggestions.

## 5. Critical reflection
Identify at least one concrete useful suggestion and one mistake/limitation discovered by human checking.

> This file is a starter only. Every member must preserve their **real** AI interactions and document genuine verification.
