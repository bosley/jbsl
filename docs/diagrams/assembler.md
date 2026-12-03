# assembler

The assembler turns Solace asm into a bytecode image. The public API is `ASSEMBLER::ParseAsm` and `ASSEMBLER::ParseAsmVector` in [internal/assembler/assembler.hpp](../../internal/assembler/assembler.hpp). All parser state lives in an anonymous namespace in [internal/assembler/assembler.cpp](../../internal/assembler/assembler.cpp). There is no assembler object.

`jbsl compile` and `jbsl run` reach it through [cmd/jbsl/compile.cpp](../../cmd/jbsl/compile.cpp). A directory is concatenated into `.__solace__file_gen.asm` before `ParseAsm`. A single asm file is parsed directly.

## Object model

```mermaid
classDiagram
    class constantdata {
        string name
        vector~uint8_t~ data
    }

    class Payload {
        vector~constantdata~ constants
        vector~uint8_t~ bytes
        string entryPoint
    }

    class MatchCall {
        regex reg
        function~bool~ call
    }

    class FunctionInformation {
        string name
        vector~uint8_t~ instructions
    }

    class ParserState {
        Bytegen nablaByteGen
        Payload finalPayload
        string currentLine
        vector~string~ currentPieces
        vector~MatchCall~ parserMethods
        map~string_uint32~ preProcessedFunctions
        map~function_labels~ preProcessedLabels
        FunctionInformation currentFunction
        vector~string~ rawFile
        bool initPointDefined
        bool isSystemBuildingFunction
        bool isParserVerbose
    }

    ParserState --> Payload
    ParserState --> FunctionInformation
    ParserState --> MatchCall
    Payload --> constantdata
    ParserState --> Bytegen : nablaByteGen
```

`entryPoint` starts as `___UNDEFINED__ENTRY__POINT___` and is set by `.init`. `preProcessedFunctions` maps a function name to the address assigned on the first pass. `preProcessedLabels` maps a function name to that function's label addresses. `call` is the only mnemonic counted as three instructions, because `createCallInstruction` emits three. The handler passes `getCurrentFunctionCouner()` as `funcFrom`. The return slot is `(currentFunction.instructions.size() / 8) + 3`, the instruction index just after those three hidden instructions.

## Project load and assemble

`compileCommand` accepts `-f` / `--filein`, `-o` / `--output`, `-p` / `--project`, and `-v` / `--verbose`. `-f` and `-p` cannot both be set. Defaults are `solace.in` and `solace.out`. `runPath` uses the same `assembleToFile` helper: a `.asm` path is a file, a directory is a project, and the bytes are written to `.__jbsl__run.out`.

```mermaid
sequenceDiagram
    participant Caller as compileCommand or runPath
    participant Assemble as assembleToFile
    participant Project as loadProject
    participant Disk
    participant Parser as ParseAsm

    Caller->>Assemble: input, isProject, output, verbose
    alt directory project
        Assemble->>Project: directory
        Project->>Disk: require a directory and config.json
        Disk-->>Project: entry and support
        Project->>Project: rotate so entry is first
        loop each listed file
            Project->>Disk: read lines
        end
        Project->>Disk: write .__solace__file_gen.asm
        Assemble->>Parser: temp file
    else single asm file
        Assemble->>Parser: input path
    end
    Parser-->>Assemble: byte vector
    Assemble->>Disk: write output
    Assemble->>Disk: delete temp file when this was a project
```

`loadProject` exits the process if the directory, `config.json`, or a listed file cannot be read. The config keys are `entry` and `support`.

## Parse

```mermaid
sequenceDiagram
    participant Caller
    participant Parse as ParseAsm or ParseAsmVector
    participant Init as initialize_assembler
    participant File as parseFile
    participant Vec as parseVector
    participant Map as parserMethods

    Caller->>Parse: asm source and verbose
    Parse->>Init: populate_parser_map
    Init->>Init: entryPoint undefined, not inside a function
    alt file path
        Parse->>File: read lines
        File->>Vec: line vector
    else line vector
        Parse->>Vec: asmVector
    end

    Note over Vec: Preprocess pass
    loop each source line
        Vec->>Vec: cut at semicolon, left-trim, chunk on whitespace outside quotes
        alt function open
            Vec->>Vec: record name to next function address
        else function close
            Vec->>Vec: reset instruction count and advance function address
        else label inside a function
            Vec->>Vec: record label at the current instruction count
            Note over Vec: label is the only line left out of rawFile
        else instruction inside a function
            Vec->>Vec: count call as 3, anything else as 1
        end
        Note over Vec: every non-label line is kept, including function bounds and directives
    end

    Note over Vec: Dispatch pass
    loop each rawFile line
        Vec->>Map: match currentPieces first token
        alt no match
            Vec-->>Parse: false, unknown instruction
        else handler returns false
            Vec-->>Parse: false
        else handler returns true
            Map-->>Vec: bytes stored on the payload or current function
        end
    end
    Vec-->>Parse: true
    Parse->>Parse: finalizePayload
```

Handler groups in `parserMethods`, in match order:

| Group | First-token match |
| --- | --- |
| Directive | `.` name, optional `8` `16` `32` `64` |
| Misc | `nop`, `size` |
| Bitwise | `lsh`, `rsh`, `and`, `or`, `xor`, `not` |
| Arithmetic | `add`, `sub`, `mul`, `div`, and the `.d` forms |
| Branch | `bgt`, `blt`, `bgte`, `blte`, `beq`, `bne`, and the `.d` forms |
| Memory | `mov`, `ldb`, `stb`, `push`, `pop`, `ldw`, `stw`, `pushw`, `popw` |
| Control | `jmp`, `call`, `pcall`, `ret`, `@jmp`, `@ret`, `yield`, `exit` |
| Function bounds | `<name:` and `>` |

`<name:` and directives are rejected while `isSystemBuildingFunction` is set. `>` is rejected when it is not set. Every other mnemonic is rejected outside a function. `.init` must appear before the first function, and it may be set once. `<name:` clears `currentFunction.instructions` and sets `isSystemBuildingFunction`. Instruction handlers append to that buffer. `>` asks bytegen for the function-start instruction, appends the buffered bytes and a function-end instruction onto `finalPayload.bytes`, then leaves the function.

A duplicate function or a duplicate label in the same function fails the preprocess pass.

## Finalize

```mermaid
sequenceDiagram
    participant Parse as ParseAsm
    participant Final as finalizePayload
    participant Bytegen as nablaByteGen
    participant Caller

    Parse->>Final: output vector
    Final->>Final: fail if entryPoint is not a known function
    Final->>Bytegen: createSegConstInstruction of constant count
    Final->>Final: append each constant's bytes
    Final->>Bytegen: createSegFuncInstruction of entry address
    Final->>Final: append finalPayload.bytes
    Final->>Bytegen: createSegBinEOF
    Final->>Final: clear lines, labels, functions, constants, bytes, and parserMethods
    Final-->>Caller: true and the image bytes
```

The image order is constant segment, constant bodies, function segment with the `.init` address, function bytes, binary end. On failure the caller is told not to use the vector.
