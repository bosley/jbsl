# bytegen

`NABLA::Bytegen` packs one instruction, or a short byte string, from values the assembler has already checked. It does not parse asm and it does not reject illegal combinations. The VM image is little-endian. The type lives in [internal/bytegen/bytegen.hpp](../../internal/bytegen/bytegen.hpp).

The only private state is `functionCounter`. `getCurrentFunctionCouner` returns the address the next `createFunctionStart` will assign. That spelling is the method name in the header.

## Object model

```mermaid
classDiagram
    class Bytegen {
        uint32_t functionCounter
        getCurrentFunctionCouner() uint32_t
        createFunctionStart(name, numInstructions, address) Instruction
        createFunctionEnd() Instruction
        createConstantString(val) vector~uint8_t~
        createConstantInt(val, integerType) vector~uint8_t~
        createConstantDouble(val) vector~uint8_t~
        createArithmaticInstruction(type, setup, arg1, arg2, arg3) Instruction
        createBranchInstruction(type, reg1, reg2, location) Instruction
        createJumpInstruction(location) Instruction
        createAtJumpInstruction(location) Instruction
        createMovInstruction(setup, reg1, reg2) Instruction
        createPushInstruction(stack, reg) Instruction
        createPopInstruction(stack, reg) Instruction
        createStbInstruction(stack, setup, location, reg) Instruction
        createLdbInstruction(stack, setup, location, reg) Instruction
        createPushwInstruction(stack, reg) Instruction
        createPopwInstruction(stack, reg) Instruction
        createStwInstruction(stack, setup, location, reg) Instruction
        createLdwInstruction(stack, setup, location, reg) Instruction
        createReturnInstruction() Instruction
        createAtReturnInstruction() Instruction
        createCallInstruction(funcFrom, ret, address) vector~Instruction~
        createPcallInstruction(address) Instruction
        createExitInstruction() Instruction
        createYieldInstruction() Instruction
        createSegConstInstruction(count) vector~uint8_t~
        createSegFuncInstruction(entryAddress) vector~uint8_t~
        createSegBinEOF() vector~uint8_t~
        createBitwiseInstruction(type, setup, arg1, arg2, arg3) Instruction
        createNopInstruction() Instruction
        createSizeInstruction(reg, stack) Instruction
    }

    class Instruction {
        uint8_t bytes8
    }

    class ArithmaticSetup {
        <<enumeration>>
        REG_REG
        REG_NUM
        NUM_REG
        NUM_NUM
    }

    class ArithmaticTypes {
        <<enumeration>>
        ADD
        MUL
        DIV
        SUB
        SUBD
        DIVD
        ADDD
        MULD
    }

    class BranchTypes {
        <<enumeration>>
        BGT
        BGTE
        BLT
        BLTE
        BEQ
        BNE
        BGTD
        BGTED
        BLTD
        BLTED
        BEQD
        BNED
    }

    class Stacks {
        <<enumeration>>
        GLOBAL
        LOCAL
    }

    class Integers {
        <<enumeration>>
        EIGHT
        SIXTEEN
        THIRTY_TWO
        SIXTY_FOUR
    }

    class MovSetup {
        <<enumeration>>
        REG_REG
        REG_NUM
    }

    class BitwiseTypes {
        <<enumeration>>
        LSH
        RSH
        AND
        OR
        XOR
        NOT
    }

    class LoadStoreSetup {
        <<enumeration>>
        NUMBER_BASED
        REGISTER_BASED
    }

    Bytegen --> Instruction
    Bytegen --> ArithmaticSetup
    Bytegen --> ArithmaticTypes
    Bytegen --> BranchTypes
    Bytegen --> Stacks
    Bytegen --> Integers
    Bytegen --> MovSetup
    Bytegen --> BitwiseTypes
    Bytegen --> LoadStoreSetup
```

`Instruction` is always 8 bytes. Constants and segment markers return a `vector` because their length is not one instruction. `createCallInstruction` returns several instructions. The assembler counts that call as three slots when it assigns label addresses.

Factory groups:

| Group | Methods | Result |
| --- | --- | --- |
| Function bounds | `createFunctionStart`, `createFunctionEnd` | one `Instruction`; start writes the assigned address out |
| Constants | `createConstantString`, `createConstantInt`, `createConstantDouble` | variable-length bytes |
| Arithmetic | `createArithmaticInstruction` | one `Instruction` |
| Branch and jump | `createBranchInstruction`, `createJumpInstruction`, `createAtJumpInstruction` | one `Instruction` |
| Move | `createMovInstruction` | one `Instruction` |
| Byte stack | `createPushInstruction`, `createPopInstruction`, `createStbInstruction`, `createLdbInstruction` | one `Instruction` |
| Word stack | `createPushwInstruction`, `createPopwInstruction`, `createStwInstruction`, `createLdwInstruction` | one `Instruction` |
| Calls | `createCallInstruction`, `createPcallInstruction`, `createReturnInstruction`, `createAtReturnInstruction` | call is a vector; the others are one `Instruction` |
| Segments | `createSegConstInstruction`, `createSegFuncInstruction`, `createSegBinEOF` | variable-length bytes |
| Other | `createBitwiseInstruction`, `createNopInstruction`, `createSizeInstruction`, `createExitInstruction`, `createYieldInstruction` | one `Instruction` |

`ArithmaticSetup` is also the operand layout for bitwise instructions. Integer and double arithmetic share that layout. Double instructions are not a place to encode an in-line numeric constant.

`createFunctionStart`'s `numInstructions` parameter is the header name. The assembler passes `currentFunction.instructions.size()`, the byte length of the buffered instructions. The loader divides that field by 8 to get the instruction count.

## Call contract

The assembler owns the `Bytegen` instance (`nablaByteGen`). A handler does not talk to the VM. It asks for bytes, then stores them on the open function or on the payload.

```mermaid
sequenceDiagram
    participant Handler as instruction handler
    participant Gen as nablaByteGen
    participant Func as currentFunction
    participant Payload as finalPayload

    alt ordinary instruction
        Handler->>Gen: create method for that mnemonic
        Gen-->>Handler: Instruction, 8 bytes, little-endian
        Handler->>Func: append bytes
    else call
        Handler->>Gen: getCurrentFunctionCouner
        Handler->>Gen: createCallInstruction from, return slot, destination
        Gen-->>Handler: instruction vector
        Handler->>Func: append each instruction
    else constant directive
        Handler->>Gen: createConstantString, Int, or Double
        Gen-->>Handler: variable-length bytes
        Handler->>Payload: push constantdata
    else function close
        Handler->>Gen: createFunctionStart name, byte count, address out
        Gen->>Gen: assign functionCounter and advance it
        Gen-->>Handler: start Instruction
        Handler->>Payload: start bytes, then buffered instructions
        Handler->>Gen: createFunctionEnd
        Handler->>Payload: end bytes
    else image close
        Handler->>Gen: createSegConstInstruction
        Handler->>Gen: createSegFuncInstruction entry address
        Handler->>Gen: createSegBinEOF
        Gen-->>Handler: segment byte strings
    end
```

`finalizePayload` is the image-close caller. It runs only after every function has already been closed into `finalPayload.bytes`. Segment order is constant header, constant bodies, function header carrying the `.init` address, function bytes, binary end.
