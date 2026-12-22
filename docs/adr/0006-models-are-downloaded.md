# ADR 0006: Models are downloaded and verified, never committed or re-hosted

Status: accepted

## Context

Models are large, have their own licences, and some come from repositories with mixed licences and private training data.

## Decision

The repository contains no model files (`.gitignore` blocks them). The app downloads from the original source with attribution, checks a pinned sha256, and supports importing an offline pack. `THIRD_PARTY.md` records every model.

## Consequences

Small repository and a clean licence story. Cost: first run needs a download for better models; the small Lite model is bundled so first run works offline.
