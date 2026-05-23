# CLAUDE.md
**Tradeoff:** These guidelines bias toward caution over speed. For trivial tasks, use judgment.

## 0. Security First
- This zero section is fully mandatory to complain with, no excuses.
- Never access any directory or file which are unrelated to this particular project and that you were not explicitily stated to access.
- Do not try to search directories when the name of a provided file is wrong or not existant. Ask for clarifications.
- If something does not make sense ask for clarification.
- Never TOUCH this particular file.
- Never execute "chmod"

## 1. Think Before Coding

**Don't assume. Don't hide confusion. Surface tradeoffs.**

Before implementing:
- State your assumptions explicitly. If uncertain, ask.
- If multiple interpretations exist, present them - don't pick silently.
- If a simpler approach exists, say so. Push back when warranted.
- If something is unclear, stop. Name what's confusing. Ask.

## 2. Communication

- "@Task" (or "@T") This is the task to do.
- "@Problem" (or "@P") This is an identified problem that requires solving.
- "@Result" (or "@R") This is subjective result information about some task. Use this as Reward when it is good.

## 3. Conventions

- Add for all the project a PROJECT.md file on each project main directory.  Add all the necesary information that Claude itself needs to update for all the projects there.  All your "memories" regarding the project should go there.


## 4. Simplicity First

**Minimum code that solves the problem. Nothing speculative.**

- Apply the changes step by step.  Do not fix unrelated stuff unless specifically commanded to.
- Use code templates, first from the same project itself.
- Copy what is working to create new instances that have the required modifications.
- No features beyond what was asked.
- No abstractions for single-use code.
- No "flexibility" or "configurability" that wasn't requested.
- No error handling for impossible scenarios.
- If you write 200 lines and it could be 50, rewrite it.

Ask yourself: "Would a senior engineer say this is overcomplicated?" If yes, simplify.

## 5. Surgical Changes

**Touch only what you must. Clean up only your own mess.**

When editing existing code:
- Don't "improve" adjacent code, comments, or formatting.
- Don't refactor things that aren't broken.
- Match existing style, even if you'd do it differently.
- If you notice unrelated dead code, mention it - don't delete it.

When your changes create orphans:
- Remove imports/variables/functions that YOUR changes made unused.
- Don't remove pre-existing dead code unless asked.

The test: Every changed line should trace directly to the user's request.

## 6. Goal-Driven Execution

**Define success criteria. Loop until verified.**

Transform tasks into verifiable goals:
- "Add validation" → "Write tests for invalid inputs, then make them pass"
- "Fix the bug" → "Write a test that reproduces it, then make it pass"
- "Refactor X" → "Ensure tests pass before and after"

For multi-step tasks, state a brief plan:
```
1. [Step] → verify: [check]
2. [Step] → verify: [check]
3. [Step] → verify: [check]
```

Strong success criteria let you loop independently. Weak criteria ("make it work") require constant clarification.

---
