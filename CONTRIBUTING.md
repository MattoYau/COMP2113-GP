# Team collaboration guide

This is a **three-person project** with a short deadline. Prefer small, reviewable changes and a permanently working `main` branch.

## Team agreements
- Choose the project topic, minimal features, coding standard, and advanced C++ topic together before dividing implementation.
- A GitHub Issue is the source of truth for each task: owner, acceptance criteria, and expected delivery.
- Use the group chat for quick decisions and blockers; record the resulting decisions in Issues or this repository.
- Avoid two people editing the same shared header without prior coordination.
- Each person contributes technical implementation or verification, plus their share of documentation and AI logs.
- Never mark unexecuted tests as passed.

## New-task command sequence

```bash
git clone https://github.com/MattoYau/COMP2113-GP.git
cd COMP2113-GP
git switch main
git pull origin main
git switch -c feature/short-task-name
# Edit and test files
git add .
git commit -m "Implement short task description"
git push -u origin feature/short-task-name
```

The clone operation is only needed once per computer. Create a new branch from the updated `main` for each subsequent task.

Open a **pull request** from your feature branch into `main`; request review from at least one other teammate. Do not directly push unfinished work to `main`.

## Pull request checklist
- [ ] All files compile using the agreed `g++ -std=c++17 -pedantic-errors` command
- [ ] New functionality has been run with normal and invalid/boundary inputs where appropriate
- [ ] Existing functionality still works
- [ ] Changes meet the linked Issue's acceptance criteria
- [ ] New functions have understandable names and comments
- [ ] Any AI assistance is recorded for inclusion in AI_USAGE.md
- [ ] Another team member can understand the change

## Daily routine
- Post a short update: completed / next / blocker.
- Integrate small PRs frequently rather than waiting for the final day.
- Everyone fetches `main` after merges.
- Resolve merge conflicts together, checking the resulting application actually runs.

## Shared interface policy
Define source-file ownership, common data models, and function signatures in an Issue before people write separate modules. Keep one person responsible for coordinating cross-module changes.

## Escalation
If a task is blocked or the assigned person cannot complete it, notify the team early, change the Issue owner/scope, and prioritize mandatory requirements over extra features.
