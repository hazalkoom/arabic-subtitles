# Security model

Protect private recordings, transcripts and diagnostics. The product is intended to work offline without accounts or telemetry. Building from source fetches dependencies. The current library and Windows diagnostic do not download models or decode media.

## Current boundaries

| Surface | Implemented controls | Remaining responsibility |
| --- | --- | --- |
| C interface | Return codes contain exceptions. The [data calls](bindings.md) check pointers and capacity; integer ranges, ordering, counts and window limits are checked before packing. Native robustness cases and fuzzing exercise these paths. | JSON parsing allocates before semantic validation. Bound message bytes upstream. Supply valid NUL-terminated input and a writable buffer of the stated size. |
| Windows probe | Validate the target directory and publish results on success. Acceleration stays off. | Review the [diagnostic](../src/platform_win/README.md) locally; an invalid path may appear on stderr. |
| Logging | Reserved fields and repaired keys are handled in the formatter. Failed and recursive delivery is counted. | Follow the [logging policy](logging.md). Redaction is the caller's responsibility. Review logs before sharing. |
| Calibration | The harness validates inputs, times separate commands and marks results as unverified. | Use only trusted local executables. A child runs with the caller's access. Records contain paths, arguments and file digests. Keep them private. |
| Build and CI | Versioned dependencies, commit-pinned external actions, hosted runners, dependency review and CodeQL. | Check licences and exact inputs during review. Dependency review does not certify all fetched artifacts. |

The [workflows](ci-cd.md) use read access by default. CodeQL has permission to submit analysis. Publication jobs have separate scopes for draft releases and attestations, Pages or container publishing. Keep device runners and privileged publishing away from pull request code. A tag name or a generated inventory does not prove a human reviewed a release.

## Planned protections

- Isolate media decoding in a separate process with time and output limits. Bound worker messages before parsing, validate their schema and keep the worker unprivileged.
- Obtain model data from original sources, verify it against a pinned manifest before loading, and review each artifact's licence. See [ADR 0006](adr/0006-models-are-downloaded.md).
- Validate Windows hardening flags, sign distribution builds and verify installer and uninstall behavior before release. No custom updater is planned.
- On Android, request minimal permissions at the point of use and prohibit cleartext traffic. Respect applications that disallow capture.

A compromised operating system is outside this model. Report concerns through [private reporting](../SECURITY.md).
