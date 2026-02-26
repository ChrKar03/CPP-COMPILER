# TriX++ Compiler

A compiler for a subset of C++ written in C, using **Flex** and **Bison**. It processes source files through a full frontend and middle-end pipeline: lexing, parsing, semantic analysis, IR generation, CFG construction, and local optimizations.

## Features

### Language Support
- Primitive types: `int`, `float`, `char`, `void`
- Integer and float literals in **decimal**, **binary** (`0b`), **octal** (`0o`), and **hexadecimal** (`0x`) bases
- String and character literals with escape sequences
- `typedef`, `const`, global and local variable declarations
- Multi-dimensional arrays
- **Classes** with single inheritance and access specifiers (`public`, `private`, `protected`)
- **Function overloading** (resolved via name mangling)
- **References** (`&`) as function parameters
- `static` local variables
- `this` pointer inside methods
- Control flow: `if/else`, `while`, `for`, `break`, `continue`, `return`
- I/O statements: `cin >>`, `cout <<`
- `sizeof` operator and type casting
- Single-line (`//`) and multi-line (`/* */`) comments
- Case-insensitive keywords

### Compiler Pipeline

```
Source (.cpp)
    │
    ▼
[Lexer - Flex]          lexer.l
    │  Tokenization, multi-base literal parsing
    ▼
[Parser - Bison]        parser.y
    │  LALR(1) grammar → AST construction
    ▼
[Semantic Analysis]     lib/analysis/
    │  Type checking, scope resolution,
    │  symbol table management, name mangling
    ▼
[IR Generation]         lib/ir/
    │  Three-Address Code (TAC) in SSA-like form
    ▼
[CFG Construction]      lib/opt/cfg.c
    │  Basic block splitting, predecessor/successor edges
    ▼
[Local Optimizations]   lib/opt/cfg_local_opt.c   (optional, -O1)
    │  • Constant Folding
    │  • Algebraic Identities
    │  • Strength Reduction
    │  • Local Value Numbering (CSE)
    │  • Dead Store Elimination
    │  • Dead Code Elimination
    ▼
[Output]
    IR code + CFG edge analysis printed to stdout
```

## Project Structure

```
.
├── lexer.l                     # Flex lexer
├── parser.y                    # Bison parser + main()
├── Makefile
├── lib/
│   ├── frontend/
│   │   ├── ast.{c,h}           # AST node definitions and constructors
│   │   ├── types.{c,h}         # Type system and type-check helpers
│   │   ├── symbols.{c,h}       # Symbol table entries
│   │   └── hashtbl.{c,h}       # Hash table for symbol tables
│   ├── analysis/
│   │   ├── semantic.{c,h}      # Semantic analysis / AST traversal
│   │   └── mangle.{c,h}        # C++ name mangling for overloading
│   ├── ir/
│   │   ├── tac.{c,h}           # IR value/instruction/use-def structures
│   │   ├── ir_gen.{c,h}        # IR code generation from AST
│   │   └── ir_symtbl.{c,h}     # IR-level symbol table
│   ├── opt/
│   │   ├── cfg.{c,h}           # CFG construction and simplification passes
│   │   ├── cfg_local_opt.{c,h} # Local optimization passes
│   │   └── dataspace.{c,h}     # Global data space management
│   └── util/
│       ├── debug.{c,h}         # Debug utilities
│       ├── utils.{c,h}         # Generic list and utilities
│       └── settings.h          # Compile-time debug flags and size constants
└── tests/                      # Example C++ source files
```

## Dependencies

- `gcc`
- `flex`
- `bison`

On Debian/Ubuntu:

```bash
sudo apt install gcc flex bison
```

## Building

```bash
make
```

The compiler binary is placed at `bin/TriX++`.

## Usage

```bash
./bin/TriX++ [options] <source_file.cpp>
```

### Options

| Flag | Description |
|------|-------------|
| `-O` / `-O1` | Enable the local optimization pipeline |
| `-Wall` | Enable compiler warnings |

### Examples

```bash
# Compile without optimizations
./bin/TriX++ tests/test1.cpp

# Compile with optimizations
./bin/TriX++ -O1 tests/opt_test.cpp

# Run the default test (tests/simple.cpp)
make run
```

## Makefile Targets

| Target | Description |
|--------|-------------|
| `make` / `make all` | Build the compiler |
| `make run` | Build and run on `tests/simple.cpp` |
| `make clean` | Remove build artifacts |
| `make count` | Count lines and characters in source files |
| `make help` | Show available targets |

## Debug Flags

Verbose output for individual passes can be toggled in `lib/util/settings.h`:

```c
#define FLEX_DEBUG       0   // Lexer token output
#define AST_DEBUG        0   // AST dump to ast.output
#define SEMANTICS_DEBUG  0   // Semantic analysis trace
#define MANGLE_DEBUG     0   // Name mangling output
#define IR_DEBUG         0   // IR generation trace
#define DATASPACE_DEBUG  0   // Data space dump to ds.output
```

## Co-Authors
- Christos Mountakis (cmountakis at uth dot gr)
- Christos Tzefronis (ctzefronis at uth dot gr)

## License

MIT License — see [LICENSE](LICENSE) for details.