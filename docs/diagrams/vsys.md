# vsys

The virtual machine executes a bytecode image produced by the assembler. `NABLA::VSYS::Machine` is the base. `LoadableMachine` reads a file into it. `ExecutionContext` is one thread of execution. Types are under [internal/vsys](../../internal/vsys).

`jbsl run` does not step the machine itself. [cmd/jbsl/main.cpp](../../cmd/jbsl/main.cpp) `runPath` assembles a `.asm` file or a project directory, then [cmd/jbsl/exec/NablaExec.cpp](../../cmd/jbsl/exec/NablaExec.cpp) loads the image and calls `step(1)` until the machine stops. A path that is neither `.asm` nor a directory is treated as an image already.

Opcode byte values live in [internal/vsys/VSysInstructions.hpp](../../internal/vsys/VSysInstructions.hpp). They are not repeated on the class diagram.

## Object model

```mermaid
classDiagram
    class Machine {
        bool running
        bool inErrorState
        uint64_t entryAddress
        uint64_t numberOfFunctions
        Memory global_memory
        vector functions
        vector executionContexts
        map externalDeviceMap
        vector queuedContexts
        IO external_device_IO
        Net external_device_Net
        Host external_device_Host
        DataStore external_device_DataStore
        attachExternal(id, device) bool
        step(stepsPerContext) ExecutionReturns
        executionContextGarbageCollection()
        isRunning() bool
        getExecutionContext(id) ExecutionContext
        addStandardExternalDevices() bool
        queueNewExecutionContext(address)
        newExecutionContext(address) bool
    }

    class LoadableMachine {
        loadFile(path) LoadResultCodes
        load_numerical_constant()
        load_string_constant()
        load_constant()
        load_function()
        load_end_of_binary()
    }

    class ExecutionContext {
        int64_t registers16
        vector contextFunctions
        Machine owner
        bool contextCompleted
        Memory global_memory
        vector functions
        uint64_t currentInstructionBlock
        stack callStack
        bool switchingFunction
        stepExecution(steps) ExecutionReturns
        isContextComplete() bool
        get_arith_lhs_rhs()
        attempt_return() bool
        hardware_execution_check() bool
        finalize_cycle()
    }

    class InstructionBlock {
        uint64_t instruction_pointer
        vector instructions
        Memory function_memory
        stack jumpStack
        bool recursion_flag
        int64_t recursion_counter
        stack instruction_pointer_history
        stack jump_history
        stack function_memory_history
    }

    class Memory {
        vector memory
        uint64_t data_back
        reset()
        hasData() bool
        getSize() uint64_t
        push_8() bool
        pop_8() bool
        get_8() bool
        set_8() bool
        push_16() bool
        pop_16() bool
        get_16() bool
        set_16() bool
        push_32() bool
        pop_32() bool
        get_32() bool
        set_32() bool
        push_64() bool
        pop_64() bool
        get_64() bool
        set_64() bool
    }

    class ExternalIf {
        <<interface>>
        execute(registers, global_memory)
    }

    class IO {
        int state
        FILE filePointer
    }

    class Net {
        uint8_t active
        sockpool socket_pool
    }

    class Host {
        uint64_t start_clock
    }

    class DataStore {
        uint64_t address_counter
        stack freed_address_pool
        map data_store
        get_address()
        free_address()
        clear_memory()
        alloc_bytes()
        copy_data()
    }

    class ExecutionReturns {
        <<enumeration>>
        OKAY
        ALL_EXECUTION_COMPLETE
        INSTRUCTION_NOT_FOUND
        UNKNOWN_INSTRUCTION
        FAILED_TO_SPAWN_EXECUTION_CONTEXT
        EXECUTION_ERROR
    }

    class LoadResultCodes {
        <<enumeration>>
        OKAY
        UNABLE_TO_OPEN_FILE
        ERROR_FAILED_TO_LOAD_CONSTANTS
        ERROR_FAILED_TO_LOAD_FUCNTION
        ERROR_UNHANDLED_INSTRUCTION
        ERROR_EOB_NOT_FOUND
        ERROR_MACHINE_IN_ERROR_STATE
    }

    LoadableMachine --|> Machine
    Machine --> Memory : global_memory
    Machine --> ExecutionContext : executionContexts
    Machine --> ExternalIf : externalDeviceMap
    ExecutionContext --> InstructionBlock : contextFunctions
    ExecutionContext --> Memory : global_memory and function_memory
    ExecutionContext --> Machine : owner
    IO --|> ExternalIf
    Net --|> ExternalIf
    Host --|> ExternalIf
    DataStore --|> ExternalIf
    Machine --> ExecutionReturns
    LoadableMachine --> LoadResultCodes
```

`ExecutionContext` is a friend of `Machine`, so a context can queue another context and look up a device. `Memory` is a template. The global store is `NABLA_VSYS_SETTINGS_GLOBAL_MEMORY_BYTES` (10000). Each function block gets a local store of `NABLA_VSYS_SETTINGS_LOCAL_MEMORY_BYTES` (10000). `data_back` is the next free byte, which is also the pop point.

`addStandardExternalDevices` builds the four devices and attaches them at the ids in [internal/vsys/VSysSettings.hpp](../../internal/vsys/VSysSettings.hpp):

| Device | Id |
| --- | --- |
| `IO` | `0x0A` |
| `Net` | `0x0B` |
| `Host` | `0x0C` |
| `DataStore` | `0x0D` |

`LoadableMachine`'s constructor calls `addStandardExternalDevices` before any file is loaded. Registers 10 through 15 are the device-calling convention. The id checked at runtime is the high byte of register 10.

## Run loop

```mermaid
sequenceDiagram
    participant Run as runPath
    participant Asm as assembleToFile
    participant Exec as NablaExec
    participant VM as LoadableMachine

    alt path ends in .asm
        Run->>Asm: file, not a project
    else path is a directory
        Run->>Asm: directory project
    else path is an image
        Run->>Run: use the path as the binary
    end
    Run->>Exec: execFile
    Exec->>VM: new LoadableMachine
    Note over VM: constructor attaches IO, Net, Host, DataStore
    Exec->>VM: loadFile
    alt load failed
        Exec-->>Run: 1
    else loaded
        loop while the machine should continue
            Exec->>VM: step 1
            alt ALL_EXECUTION_COMPLETE
                Exec->>VM: delete
                Exec-->>Run: 0
            else OKAY
                Exec->>Exec: continue
            else instruction, spawn, or execution error
                Exec-->>Run: 1
            end
            alt gc_cycle seconds have elapsed
                Exec->>VM: executionContextGarbageCollection
            end
            alt isRunning is false
                Exec->>Exec: leave the loop
            end
        end
    end
    Run->>Run: delete .__jbsl__run.out when this run compiled first
```

`NablaExec` defaults `gc_cycle` to 30 seconds. A second `execFile` on the same object deletes a machine that is no longer running, and refuses one that still is.

## Load file

`loadFile` walks the image with a status of `IDLE`, `EXPECT_CONSTANT`, `EXPECT_FUCNTION`, or `STOP_READING`. The constant and function status names are spelled that way in the source.

```mermaid
sequenceDiagram
    participant Exec as NablaExec
    participant VM as LoadableMachine
    participant Mem as global_memory
    participant Funcs as functions

    Exec->>VM: loadFile path
    alt inErrorState
        VM-->>Exec: ERROR_MACHINE_IN_ERROR_STATE
    else file will not open
        VM-->>Exec: UNABLE_TO_OPEN_FILE
    else open
        loop until STOP_READING or read ends
            alt IDLE and constant segment
                VM->>VM: read 8-byte constant count
                Note over VM: zero constants returns to IDLE
            else IDLE and function segment
                VM->>VM: read 8-byte entry address
            else IDLE and anything else
                VM-->>Exec: ERROR_UNHANDLED_INSTRUCTION
            else EXPECT_CONSTANT
                VM->>VM: load_constant
                alt int, double, or string
                    VM->>Mem: push the value
                else not a constant opcode
                    VM-->>Exec: ERROR_UNHANDLED_INSTRUCTION
                end
            else EXPECT_FUCNTION and function end
                VM->>VM: consume the remaining 7 bytes
            else EXPECT_FUCNTION and function create
                VM->>VM: read the instruction-byte count
                VM->>Funcs: push one uint64 per 8 bytes
            else EXPECT_FUCNTION and binary end
                VM->>VM: consume the remaining 7 bytes
                VM->>VM: STOP_READING
            else EXPECT_FUCNTION and anything else
                VM-->>Exec: ERROR_UNHANDLED_INSTRUCTION
            end
        end
        alt status is not STOP_READING
            VM-->>Exec: ERROR_EOB_NOT_FOUND
        else closed on the end marker
            VM->>VM: entryAddress equals the function-segment address
            VM-->>Exec: OKAY
        end
    end
```

Integer width comes from the low two bits of the constant opcode: 1, 2, 4, or 8 bytes, pushed with `push_8`, `push_16`, `push_32`, or `push_64`. A double is 8 bytes. A string is a length byte followed by that many bytes, each pushed with `push_8`. A failed push is `ERROR_FAILED_TO_LOAD_CONSTANTS`. A short function read is `ERROR_FAILED_TO_LOAD_FUCNTION`.

## Step and garbage collection

```mermaid
sequenceDiagram
    participant Exec as NablaExec
    participant VM as Machine
    participant Ctx as ExecutionContext

    Exec->>VM: step steps
    alt inErrorState
        VM-->>Exec: EXECUTION_ERROR
    else able to step
        opt not yet running
            VM->>VM: clear contexts and set running
            VM->>Ctx: newExecutionContext at entryAddress
            alt address is past functions
                VM-->>Exec: FAILED_TO_SPAWN_EXECUTION_CONTEXT
            end
        end
        loop each existing context
            alt context is already complete
                VM->>VM: count it
            else live
                VM->>Ctx: stepExecution steps
                alt not OKAY and not ALL_EXECUTION_COMPLETE
                    VM-->>Exec: that error
                end
            end
        end
        loop each queuedContexts address
            VM->>Ctx: newExecutionContext
        end
        VM->>VM: clear the queue
        alt every context is complete
            VM->>VM: running false
            VM-->>Exec: ALL_EXECUTION_COMPLETE
        else some context remains
            VM-->>Exec: OKAY
        end
    end
```

`pcall` does not create the new context inside the instruction. It calls `queueNewExecutionContext`, and `step` builds those contexts after every current context has been stepped.

`executionContextGarbageCollection` copies contexts whose `isContextComplete` is false into a new vector and replaces `executionContexts`. Completed contexts stay in the vector until that call. `NablaExec` is what schedules it.

## One context step

`stepExecution` repeats `steps` times. Each pass reads `instruction_pointer` from the current `InstructionBlock`. The high byte of the `uint64_t` instruction is the operation. The opcode is that byte with the low two bits cleared. Those two bits are the operand id (`REG_REG`, `REG_NUM`, `NUM_REG`, `NUM_NUM`).

```mermaid
sequenceDiagram
    participant VM as Machine
    participant Ctx as ExecutionContext
    participant Block as InstructionBlock
    participant Dev as ExternalIf

    VM->>Ctx: stepExecution
    alt instruction pointer is past the block
        Ctx->>Ctx: attempt_return
        alt call stack empty
            Ctx-->>VM: ALL_EXECUTION_COMPLETE
        else returned
            Ctx->>Ctx: finalize_cycle
        end
    else instruction fetched
        alt jmp
            Ctx->>Block: set instruction_pointer
            Note over Ctx: continue skips hardware and finalize
        else at-jmp
            Ctx->>Block: push the current pointer, then set the destination
            Note over Ctx: continue skips hardware and finalize
        else opcode then hardware
            alt arith, bitwise, mov, stack, size, nop
                Ctx->>Block: read or write registers and memory
            else at-ret
                Ctx->>Block: pop jumpStack onto instruction_pointer
            else call sequence
                Note over Ctx: three opcodes, emitted together by bytegen
                Ctx->>Ctx: INS_CS_SF pushes the caller function
                Ctx->>Ctx: INS_CS_SR pushes the return instruction
                Ctx->>Ctx: INS_CALL switches currentInstructionBlock
                opt destination is the current function
                    Ctx->>Block: save pointer, memory, and jump stack, then reset them
                end
            else pcall
                alt destination is the current function
                    Ctx-->>VM: EXECUTION_ERROR
                else another function
                    Ctx->>VM: queueNewExecutionContext
                end
            else yield
                alt call stack empty
                    Ctx->>Ctx: contextCompleted
                    Ctx-->>VM: OKAY
                else caller is on the stack
                    Ctx->>Ctx: pop return slot and caller, switch block, set switchingFunction
                end
            else ret
                Ctx->>Ctx: attempt_return
                alt call stack empty
                    Ctx-->>VM: ALL_EXECUTION_COMPLETE
                end
            else exit
                Ctx->>Ctx: contextCompleted
                Ctx-->>VM: ALL_EXECUTION_COMPLETE
            else unknown opcode
                Ctx-->>VM: UNKNOWN_INSTRUCTION
            end
            Ctx->>Ctx: hardware_execution_check
            alt register 10 is zero
                Ctx->>Ctx: no device
            else high byte is not a mapped device
                Ctx-->>VM: UNKNOWN_INSTRUCTION
            else device is mapped
                Ctx->>Dev: execute registers and global_memory
                Note over Dev: the device clears register 10
            end
            Ctx->>Ctx: finalize_cycle
        end
    end
```

`finalize_cycle` increments the instruction pointer unless `switchingFunction` is set. Call and yield set that flag so the pointer of the destination block is left alone for this cycle.

`attempt_return` pops a return slot and a function id. If that function is the current one, the matching recursion history is restored and the pointer, local memory, and jump stack come back with it. Otherwise the current block's local memory and jump stack are cleared, its pointer is reset, and the context resumes at the caller's saved slot.

A new context builds one `InstructionBlock` per loaded function, points each block at that function's instruction vector, zeroes the 16 registers, and starts at `startAddress`.
