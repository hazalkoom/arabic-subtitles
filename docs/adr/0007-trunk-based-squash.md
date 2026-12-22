# ADR 0007: Trunk-based development with squash merges

Status: accepted

## Context

A one-person project with AI agents producing many small commits needs a history that stays readable and releasable.

## Decision

One permanent branch (`main`), short-lived topic branches (3 days), PRs of 400 lines or fewer, squash merge with the PR title as a Conventional Commit, immutable signed tags for releases, release branches only for back-ports.

## Consequences

Clean linear history, easy changelogs, `main` always releasable. Cost: individual branch commits are not kept on `main`; discipline about PR size replaces the safety of long branches.
