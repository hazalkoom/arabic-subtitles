# Architecture decision records

One page per significant decision: context, decision, consequences. Add a new numbered file when you change a decision or add a dependency. Never edit an accepted ADR's decision; supersede it with a new one.

- [0001: A pure C++17 core shared by every platform](0001-pure-cpp-core.md) (accepted)
- [0002: Qt 6.8 LTS Widgets for the Windows UI](0002-qt-for-windows-ui.md) (accepted)
- [0003: One C interface with JSON in and JSON out for all languages](0003-json-c-abi.md) (accepted)
- [0004: Speech engines run in a separate worker process](0004-worker-process.md) (accepted)
- [0005: Build ggml with runtime CPU variants and backends as DLLs](0005-ggml-runtime-cpu-variants.md) (accepted)
- [0006: Models are downloaded and verified, never committed or re-hosted](0006-models-are-downloaded.md) (accepted)
- [0007: Trunk-based development with squash merges](0007-trunk-based-squash.md) (superseded by 0010)
- [0008: Size and complexity limits are enforced by tools](0008-enforced-size-limits.md) (accepted)
- [0009: Android uses a Kotlin shell over the shared core](0009-android-kotlin-shell.md) (proposed)
- [0010: Retain logical commits with rebase merges](0010-trunk-based-rebase.md) (accepted)
- [0011: Deliver a Fedora desktop demo before hardware certification](0011-product-first.md) (accepted)
