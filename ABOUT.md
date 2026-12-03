# JBSL 

This will be a revitalization of the nabla project. I made a 64bit risc vm in c++ in the early 2020s
contained in `nabla-project` locally, but hosted here: https://github.com/NablaVM 

JBSL is going to be an evolution of the original language. JBSL will re-implement through re-structureing and selective re-implementation of the nabla system. 

I plan to move the contents of libnabla/ solace/ etc into a more `golang-structured` project
that will still us C++ and CMake, but the organizational structure will mirror that of
`cmd/solace` `cmd/nabla` with `pkg` at the top level for indipendant libraries that stand alone
and `internal` for any compositional usage of `pkg` that is specific to the core shared operations
of the binaries. 

Each binary will contain its own subdirectory structure as-needed for application-specific code

In `nabla-project/doc-file-pile` we have the language specification, and in `nabla-project/solace` we have the old solace assembler.

# Stage 1

Build-out jbsl sturcture, moving/copying all source files from mentioned locaitons, to get solace and nabla building in JBSL (not on the system) as-is (as it currently exists)

## Completed

I merged the `nabla` and `solace` binaries into a singular `jbsl` under `run` and `compile` both things can be executed, no actual changes to the project has occurred

# Stage 2

Make a bot do object diagrams of the VM, compiler, and runtime. We need mermaid docs representing what is already made 6 (almost 7) years ago and im not making them myself.

under `docs/diagrams` each of the `internal` packages should have a single diagram file named after them that fully details the sequences in sequence diagrams, and the object models of objects inside them. 

## Completed

Bots did the work. I checked it over and it looked good enough for who its for.

While it was doing this i was fixing hte build for cppu test. all tests running and passing as they
were when we migrated the code to jbsl so thats great

# Stage 3

Begin upgrading parts of the vm execution for greater insight at runtime. The goal is to work with and hand-program some asm for a bit to remember the specific pain points i was having debugging compiled binaries when i waas attempting to make the high level langauge that compiled TO solace bytecode. 

I figure once a good bin viewer/player with a fancy tui or something is made and it makes it easy to trace runs and show the asm next to binary with like a highlighted line and vm register displayed on the output so as it plays through the program we can manually step and see each state change, then and only then will i attempt a hll again. 

perhapts ftxui and a `jbsl dbg <target>` command that compiles and runs to a tui that shows registers, stacks, and allows us to poke/prod/rewrite the bin/? 