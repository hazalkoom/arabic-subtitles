# ADR 0008: Size and complexity limits are enforced by tools

Status: accepted

## Context

AI agents and tired humans produce long functions. Reviewers cannot reliably catch that by eye.

## Decision

Functions 20 lines or fewer, 4 parameters, complexity 8 (lizard); files 300 lines (script); module boundaries (script); formatting (clang-format); all in CI. Class size and nesting are review rules.

## Consequences

Small, nameable, testable units and fast reviews. Cost: more functions, and occasional contortions near a limit; the answer is a better helper name, not a higher limit, and any exception needs an ADR.
