# Pascal compiler project

A compiler project written in C for a Pascal-like language, developed for a university compilers course.

The implementation combines a lexical analyzer, a recursive-descent parser, a symbol table, semantic checks for declarations and uses of identifiers, and generation of textual stack-machine instructions. The repository includes sample input programs in `.pas` files.

## Build and run

With GCC installed:

```sh
gcc -Wall -Wextra compilador.c -o compilador
./compilador teste_simples.pas
```

On Windows, run `compilador.exe teste_simples.pas`. Instructions and diagnostics are printed to standard output.

The project was built using MSYS2 GCC 16.2.0 on Windows. Four supplied examples exited successfully; the remaining ten returned lexical or semantic errors, including nine that use undeclared variables and one negative exponent. See [example investigation](EXAMPLE-INVESTIGATION.md) for the observed causes and follow-up experiments. Small checks for a declared variable, an undeclared variable, and a duplicate declaration produced the expected success or diagnostic. This does not establish full correctness or validate the generated instructions on a virtual machine.
## Project contents

- `compilador.c`: compiler implementation.
- `*.pas`: sample inputs, including examples intended to exercise errors and comments.
- `EXAMPLE-INVESTIGATION.md`: observed errors and follow-up experiments.

## Scope and limitations

This is an academic implementation of a Pascal-like language, not a complete Pascal compiler. The sample inputs and the generated instruction stream need further validation; no virtual machine or automated test suite is included in the supplied project.

## Authorship

Developed individually by Gustavo Fugulin Soares da Silva for a university course.

## Assistance

The original source referenced an unavailable hashMack.o. An AI assistant implemented a replacement identifier hash function, corrected comment handling, and helped run the checks described above. The replacement may assign different symbol-table buckets from the original. Independent explanation and review of this change remain pending.
