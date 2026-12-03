# Project history

## 2026-12-03 ? Initial implementation and executable output

- Created pcc (philosophical C compiler), MIT licensed, in C99.
- Initial implementation emitted text; user clarified that compilation must
  produce an executable which prints the question when run. Replaced text
  output with an embedded native C runtime, patched with a question selected
  at compile time. No external compiler is needed by installed pcc.
- Default output: a.exe on Windows, a.out on Unix. Added -o, --why, stdin,
  --list/help/version, exclusive output creation and input alias protection.
- Windows runtime waits for a key when it owns a newly opened interactive
  console, so double-click output stays visible; redirected launch was tested.
- Added Make/CMake builds, manual, examples, Windows user installer, and CI
  for Linux/macOS/Windows with tagged release packages and checksums.
- Windows GCC 16.1 build passes with warnings as errors; all eight integration
  tests pass. Tests execute actual outputs with an empty PATH, check default
  output, question membership, stdin/large/invalid inputs, and file preservation.
- Installed pcc 1.1.0 to C:\Users\HONOR\AppData\Local\Programs\pcc\bin,
  added it to user PATH, broadcast environment update, and verified invocation
  by name generates a working executable. Existing terminals may need reopening.
- GitHub account arkocode authenticated and public repository created:
  https://github.com/arkocode/pcc. Source published. GitHub Actions run 47103349053 passed native executable
  tests and archive packaging on Linux x86_64, macOS ARM64, and Windows x86_64.
- Windows binaries are unsigned. macOS outputs use system ad-hoc codesign.

## 2026-12-03 ? Published release verification

- Published https://github.com/arkocode/pcc/releases/tag/v1.1.0 with Linux,
  macOS, and Windows archives plus SHA-256 files after successful tagged CI.
- Downloaded the public Windows archive, verified its checksum, and passed all
  eight integration tests using its MSVC-built pcc.exe.
- Installed that exact release executable to the user PATH location above;
  verified pcc invoked by name emits a working program printing Why?.
