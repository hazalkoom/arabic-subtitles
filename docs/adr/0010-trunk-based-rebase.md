# ADR 0010: Retain logical commits with rebase merges

Status: accepted. Supersedes the merge strategy of [ADR 0007](0007-trunk-based-squash.md).

## Context

A single import spans the core, platform probe, tests and tooling. Keeping those changes distinct helps reviewers and future maintainers isolate regressions.

## Decision

Keep one protected integration branch and short topic branches. Use Rebase and merge for pull requests. Require the current base, a successful GitHub Actions `ci-gate` and resolved threads. Keep signed release tags immutable. Use zero formal approvals while there is only one maintainer; CODEOWNERS routes reviews for contributors.

## Consequences

Each retained commit needs a clear subject and one purpose. Rebasing creates new IDs. Record CI evidence against the reviewed head and verify the resulting main build separately. Keep the usual 400-line PR limit after the initial project import.
