# Contributing

See the README for how to build and test GuitarComposer.

## Conventions

- The project uses LLVM code style with `PascalCase` naming for types, `camelCase` for functions, `camelCase_` for private and protected members, `camelCase` for public members, and `kCamelCase` for constants.
- Always use braces around `if`, `else`, `for` and `while` bodies, even single statements.
- `.clang-format` and `.clang-tidy` enforce these rules. Run `git clang-format` on changed lines and `run-clang-tidy -p <build-dir>` before pushing; CI runs the same clang-tidy checks.
- A beat in the code refers to a quarter note, unless explicitly stated otherwise, and are stored as `double`.
- Limit test names to 75 characters and avoid `[`, `]`, `*` or `\` characters. CLion doesn't like too long names and those characters.
