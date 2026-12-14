# B-Minor Parser and Syntax Highlighter

A command-line tool by Parsa Pourghasemi that tokenizes and parses B-Minor source code. It writes an abstract syntax tree (AST), generates a syntax-highlighted HTML page, and prints colored tokens in the terminal.

## Build

From the repository root, use a C++17 compiler such as Clang or GCC.

```sh
c++ -std=c++17 src/main.cpp -o bminor
```

## Run

```sh
./bminor path/to/program.bm highlighted.html
```

The AST is saved alongside the input as `program.bm.ast.txt`. If you omit the HTML output path, the tool saves the page alongside the input as `program.bm.html`.

## Examples and documentation

- [Sample B-Minor program](examples/sample.bm)
- [Sample AST](examples/sample.bm.ast.txt)
- [Sample HTML output](examples/sample.html)
- [Project report (PDF)](README.pdf)
- [B-Minor grammar (PDF)](docs/grammar.pdf)
