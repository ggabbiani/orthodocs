---
name: project-status
description: Reports the project status by comparing completed work (git history) against the open items in TODO.md. Use when the user asks for a status update, a progress check, or what is left to do.
disable-model-invocation: true
---

# Project status

1. Read `TODO.md` and separate completed items (`[x]`) from open ones (`[ ]`).
2. Review recent work:
   - `git fetch` first, then use `git log --oneline origin/trunk -20`
     so the report includes everyone's latest commits
   - `git status` for uncommitted local changes
3. For each open item, check the code and the commits to determine whether
   it is actually done, partially done, or not started.
   Do not rely on the checkbox alone: verify.
4. Also flag work done in commits that does not match any item in the list.

## Response format

- **Recently completed**: short list
- **Still open**: each item with its status (not started / in progress / needs verification)
- **Inconsistencies**: items marked open but already done, or work outside the list
- **Suggested next step**: one only, the most sensible one

Do not edit `TODO.md` on your own: propose the changes and wait for confirmation.