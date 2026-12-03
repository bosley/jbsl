# JBSL

JBSL is a revitalization of [Nabla](https://github.com/NablaVM), a 64-bit register RISC virtual machine written in C++ in the early 2020s. The old system was split across several repositories. This tree puts the assembler and the VM back in one place, in a layout closer to a Go module, and keeps the original behavior while the language is reworked.

The original pieces, all under [github.com/NablaVM](https://github.com/NablaVM):

| Repo | What it was |
| --- | --- |
| [nabla](https://github.com/NablaVM/nabla) | The VM. Loaded a bytecode image and stepped it. |
| [solace](https://github.com/NablaVM/solace) | The assembler. Turned Nabla asm, or an asm project, into that image. |
| [libnabla](https://github.com/NablaVM/libnabla) | Shared libraries: assembler, bytecode generator, and the machine. |
| [doc-file-pile](https://github.com/NablaVM/doc-file-pile) | Working notes from that development. Copies live under `docs/`. |

Nabla asm is fixed-width 64-bit instructions. There are 16 registers (`r0`–`r15`). Every instruction lives in a function. Each function gets its own local stack; the global stack and the registers are shared. On entry, constants are loaded onto the global stack in source order. Registers `r10`–`r15` are reserved for devices: IO (`0x0A`), network (`0x0B`), host (`0x0C`), and data store (`0x0D`).

`nabla` and `solace` are already one binary here. `jbsl compile` is the old assembler. `jbsl run` assembles when it has to, then executes. The instruction set and the image format are unchanged.

## Layout

C++ and CMake. The directories follow a Go-style split.

```
cmd/jbsl/          the jbsl binary (compile, run, and the executor)
pkg/               libraries that stand on their own
  endian/          byte order
  json/            nlohmann/json
  termcolor/       ikalnytskyi/termcolor
  sockets/         TCP/UDP helpers used by the net device
  util/
internal/          pieces composed for the binaries
  assembler/       Solace parser. Turns asm into an image.
  bytegen/         Packs one instruction from values the parser already checked.
  vsys/            The machine, memory, execution contexts, and devices.
docs/              Notes and diagrams. Working documents, not a spec.
vm/target/code/    Standalone asm programs written while Solace and the VM were built.
vm/target/project/ Example multi-file asm project (config.json plus support files).
```

`pkg` is for libraries that do not know about the VM. `internal` is where those libraries are composed into the assembler and the machine. A future binary gets its own directory under `cmd/` and keeps application-only code there.

## Build

CMake 3.16 or newer, and a C++17 compiler.

```
cmake -S . -B build
cmake --build build -j
```

The binary is `build/cmd/jbsl/jbsl`.

Tests are the original CppUTest suites. They need CppUTest 3.8 or newer, found through `pkg-config`, or a tree pointed at by `CPPUTEST_HOME`.

```
cmake -S . -B build -DCOMPILE_TESTS=ON
cmake --build build -j
```

Each suite runs as a post-build step. `-DVM_DEBUG_OUTPUT=ON` turns on VM debug output.

## Use

```
jbsl run path/to/file.asm
jbsl run path/to/project-dir
jbsl run path/to/image.bin

jbsl compile -f path/to/file.asm -o program.bin
jbsl compile -p path/to/project-dir -o program.bin
```

`run` looks at the path. A `.asm` file is assembled and executed. A directory is assembled as a project (`config.json` names the entry file and the support files) and executed. Anything else is loaded as a bytecode image. A temporary image from `run` is removed after the machine stops.

`compile` writes the image and leaves it. `-v` prints assembler progress. With no `-f` or `-p`, it reads `solace.in` and writes `solace.out`, which is the old Solace default. `jbsl compile -h` lists the flags.

`vm/target/code/` holds single-file programs (arithmetic, calls, IO, host, net, yield). `vm/target/project/example_project/` is a small project: `main.asm` plus `host/`, `io/`, and `math/`.

## Docs

`docs/` is the working notes from building the Nabla VM. The diagrams under `docs/diagrams/` were drawn from the code in this tree.

| Path | Contents |
| --- | --- |
| `docs/diagrams/assembler.md` | Parser object model and how a file becomes an image. |
| `docs/diagrams/bytegen.md` | How one instruction is packed. |
| `docs/diagrams/vsys.md` | Machine, loadable image, execution context, memory, devices. |
| `docs/asm/` | Asm overview and the instruction listing. |
| `docs/vm/` | Layout, binary image format, recursion notes, device register maps. |

An image is three segments: constants, functions, then an end-of-binary marker. `LoadableMachine` is what reads that file into a `Machine`. `jbsl run` does not step the machine itself. It loads the image and calls `step` until the machine stops.

## Where this is

The move into this tree is done, and the old tests pass. Nothing in the instruction set or the executor has been redesigned.

The next piece of work is runtime visibility.

## License

MIT. Copyright (c) 2020 NablaVM — Josh A. Bosley. See `LICENSE`.

`pkg/json` is [nlohmann/json](https://github.com/nlohmann/json). `pkg/termcolor` is [ikalnytskyi/termcolor](https://github.com/ikalnytskyi/termcolor); its license is in `pkg/termcolor/LICENSE.txt`.
