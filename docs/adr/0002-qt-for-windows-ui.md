# ADR 0002: Qt 6.8 LTS Widgets for the Windows UI

Status: accepted

## Context

The UI needs right-to-left layout, drag and drop, high DPI and accessibility, written in C++ by a small team.

## Decision

Use Qt 6.8 LTS Widgets, dynamically linked (LGPL). Pin 6.8 because it supports Windows 10 1809; Qt says 6.12 is the last release for Windows 10, so the next upgrade is a Windows-floor decision.

## Consequences

Mature RTL support and one language for the app. Cost: Qt's licence obligations (dynamic linking, notices) and a larger install. WinUI 3 or Electron were rejected: a second language, or a very large runtime on weak machines.
