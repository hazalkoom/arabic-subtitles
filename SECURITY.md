# Security policy

## Reporting a vulnerability

Please **do not open a public issue**. Use GitHub's private vulnerability reporting (the "Report a vulnerability" button on the Security tab). Include what you found, how to reproduce it, and which version. You will get an acknowledgement within 7 days.

## Scope

This app runs entirely on your machine and sends nothing anywhere except model downloads you request. The most security-relevant parts are: parsing media files, loading model files, the worker-process protocol, and the installer. The threat model is in `docs/security-model.md`.

## Supported versions

Only the latest release receives security fixes while the project is pre-1.0.
