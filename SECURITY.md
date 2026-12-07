# DLS-X Security Policy

## Supported Versions

Security updates are provided for actively developed versions of DLS-X.

| Version | Support |
|---|---|
| 1.x | Active development |
| 2.x | Planned |

Support status may change as the project evolves.

## Reporting a Vulnerability

If you discover a security vulnerability in DLS-X, please report it responsibly.

When reporting an issue, include:

- A clear description of the vulnerability.
- Affected DLS-X version.
- Steps to reproduce the issue.
- Potential security impact.
- Screenshots or logs, if available.

## Responsible Disclosure

Please follow these guidelines:

- Do not publicly disclose vulnerabilities before they are addressed.
- Do not exploit vulnerabilities against other users.
- Do not access, modify or delete other people's data.
- Give maintainers reasonable time to investigate and fix the issue.

## Security Areas

The following areas may require security review:

- Project file loading and parsing.
- Custom component definitions.
- Mod loading and execution.
- External file access.
- Memory management.
- User-created circuit data.

## Mod Security

DLS-X plans to introduce a modding system.

Mods should be treated as potentially untrusted content.

Future security improvements may include:

- Mod permission management.
- File access restrictions.
- Mod validation.
- Isolation of potentially unsafe operations.

## Security Updates

Security fixes and relevant changes will be documented in the project's [CHANGELOG.md](CHANGELOG.md).

---

**DLS-X — Security is part of the architecture.**
