# Security Policy

## Reporting a vulnerability

Please do not report security vulnerabilities in public issues or pull
requests.

Use the repository's **Security** tab and its private vulnerability reporting
feature when available. Include:

- affected commit, release, or file path;
- impact and relevant threat assumptions;
- a minimal reproduction or proof of concept, where safe;
- any known workaround or mitigation.

If private vulnerability reporting is unavailable, contact the repository
maintainers privately through a verified GitHub contact method. Do not publish
a report merely because the preferred private route is unavailable.

## Scope

Security reports are welcome for memory-safety issues, ABI misuse, incorrect
handle validation, privilege-boundary mistakes, unsafe parsing, lifetime and
concurrency bugs, and vulnerabilities in repository tooling or generated
artifacts.

This is an experimental project. No release should be assumed suitable for
security-critical or production use unless its documentation explicitly says
otherwise.

## Supported versions

Until the project publishes a stable release policy, security fixes are
considered for the latest development branch. Older snapshots may not receive
backports.
