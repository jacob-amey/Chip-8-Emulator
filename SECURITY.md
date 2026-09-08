# Security policy

## Supported versions

ByteChip8 is a small portfolio project. Security fixes target the latest commit on `main` and
the most recent tagged release; older versions do not receive backports.

## Reporting a vulnerability

Use GitHub's **Security → Report a vulnerability** flow when private vulnerability reporting
is enabled. Include the affected version, platform, impact, smallest reproducible input, and
any sanitizer or debugger evidence. Please avoid attaching copyrighted ROMs or including
secrets and personal data.

If private reporting is unavailable, open a minimal public issue that requests a private
contact channel without disclosing exploit details. This repository has no network service,
authentication layer, or elevated helper; the most relevant reports are memory-safety,
malicious-ROM, build-supply-chain, and package-integrity issues.

Reports are reviewed on a best-effort basis. Confirmed issues will receive a regression test,
a fix on `main`, and release-note credit unless the reporter prefers anonymity.
