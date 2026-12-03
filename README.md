# pcc ? philosophical C compiler

You wrote the code. But why?

```console
$ pcc hello.c -o hello
$ ./hello
What for?
```

A tiny joke compiler written in C99. It reads a source file and creates a real
native executable that prints a philosophical question when run. Each compilation
chooses a question; that executable keeps its answer on subsequent runs.
`--why` always chooses `Why?`.

No C parsing or validation: even invalid C is welcome. Your source is never
executed. The generated program runs independently of pcc and needs no compiler,
interpreter, or external data files. Targets match the OS and architecture of
the pcc binary; cross-compilation is not supported.

## Install

Download an archive for your platform from [Releases](https://github.com/arkocode/pcc/releases).
Extract it, and add its `pcc/bin` directory to PATH.

On Windows, run `powershell -ExecutionPolicy Bypass -File .\pcc\install-windows.ps1`
from the extraction directory. This installs to `%LOCALAPPDATA%\Programs\pcc\bin`
and adds that directory to your user PATH. Open a new terminal, then run
`pcc --version`. To uninstall, delete that installation directory and remove
its entry from your user PATH. Windows binaries are unsigned.

The name `pcc` is also used by the unrelated Portable C Compiler. Avoid an
installation prefix that would replace an existing tool.

### Build from source: Linux / macOS

Requires a C99 compiler, Make, and Python 3 (build and tests only).

```sh
git clone https://github.com/arkocode/pcc.git
cd pcc
make
make test
sudo make install
```

For a user installation: `make install PREFIX="$HOME/.local"`, then add
`$HOME/.local/bin` to PATH. Uninstall with `make uninstall` using the same
`PREFIX` (and `sudo` if needed). `DESTDIR` is supported for packaging.
On macOS, pcc uses the system `/usr/bin/codesign` to ad-hoc sign generated
executables, as required on Apple Silicon. No developer certificate is needed.

### Build from source: Windows / any CMake platform

Requires CMake 3.16+, Python 3, and a C compiler (Visual Studio Build Tools or
MinGW on Windows).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix ./installed
```

Add `installed/bin` to PATH. Windows users can instead run
`powershell -ExecutionPolicy Bypass -File scripts/install-windows.ps1 -BinaryPath build/Release/pcc.exe`
(use `build/pcc.exe` for MinGW). Remove the `installed` directory to uninstall
that local CMake installation.

## Usage

```sh
pcc hello.c                  # creates a.out (a.exe on Windows)
pcc hello.c -o hello         # creates ./hello; use hello.exe on Windows
./hello                     # prints the question
pcc --why hello.c -o why     # ./why will print Why?
pcc --why - -o why2          # read source from stdin until EOF
pcc --list                  # show the question collection
pcc --help
pcc --version
pcc -o result -- -strange.c  # filename beginning with a dash
```

Windows example:

```powershell
pcc hello.c -o hello.exe
.\hello.exe
```

Double-clicking a generated Windows program prints the question and waits for
a key before closing its new console. Running it from a terminal or with
redirected input/output exits immediately after printing.

One input file per invocation; `-` means stdin. Output must be a file path.
Compilation is silent on success. Existing output files are refused; remove
an old executable before recompiling to the same path. Input is read completely
using constant memory; empty files work. Random selection is for amusement and
may repeat. Diagnostics go to stderr. Exit status: `0` success, `1` I/O or signing
failure, `2` command-line error. `--help`, `--version`, and `--list` exit immediately.

## How it works

The build compiles a small C runtime and embeds its native image inside pcc.
Compiling with pcc writes that image with the selected question in a reserved
128-byte slot. No external C compiler is needed after pcc itself is built.
On Unix, the output receives executable permissions subject to your umask.

## Releases

Tagging `v*` runs builds and native executable tests on Linux, macOS, and Windows,
then uploads installation archives and SHA-256 checksums to the GitHub release.

MIT licensed. The compiler has questions; the license has answers.
