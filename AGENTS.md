# Coding agent instructions
Read README and the entire wiki before making architectural changes. The owner wants a real standalone appliance, not a desktop skin with extra controls. Preserve the approved UI references and 800×480 target. Treat the DDJ-400 as the first hardware milestone and GRV6 as a separate compatibility gate. Prefer upstream Mixxx capabilities; do not write a new audio engine unless evidence and explicit approval justify it.

- Inspect the repository and existing work before editing; do not overwrite unrelated changes. If empty, establish a minimal scaffold only after identifying the integration approach.
- Verify upstream release/commit, license, build instructions, ARM64 dependencies, renderer/UI APIs, controller mappings and USB formats. Record links, commit IDs and evidence in `wiki/research.md`.
- Separate verified facts, assumptions, simulated fixtures and hardware-only tests. Never claim real controller/latency/USB testing from a mock environment.
- Keep audio callbacks free of blocking I/O, allocation where avoidable, UI calls and logging. Use established engine mechanisms and thread-safe state boundaries.
- Keep source media read-only by default; no USB formatting, destructive commands, or writes to Rekordbox databases. Never distribute proprietary firmware, music or credentials.
- Use reusable components, small focused changes, tests and documented build commands. Do not fork upstream unnecessarily; record reasons for changes and comply with GPL and dependency licenses.
- Do not silently relax acceptance criteria. Report blockers, failed tests, and exact commands for manual hardware validation. No real-time performance guarantees without measurements.
- No stems, cloud accounts, streaming, Pro DJ Link or custom hardware in the first milestone. Do not implement all roadmap items in one pass.
- Maintain a progress log and decision records. Prefer completing an end-to-end thin slice over speculative scaffolding. Ask for approval before irreversible system changes or major scope changes.
