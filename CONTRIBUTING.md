# Contributing to pi-ast-grep

This guide describes how the code is organized and the rules every change follows. The goal is simple, readable code that uses the idioms of Reason and OCaml, with the domain expressed in types.

## Setup

```sh
mise install
opam switch create . 5.5.0 --deps-only --with-test -y
eval $(opam env)
npm ci
```

| Command | Effect |
|---|---|
| `dune build` | Build the extension and the tests |
| `npm test` | Build and run every Jest suite |
| `npm run fmt` | Format the Reason sources (`dune build @fmt --auto-promote`) |

The CI checks formatting, builds and runs the tests on every push.

## Architecture

```
src/
├── core/         Pure domain logic. Knows nothing about pi, Node or processes.
├── bindings/     Typed externals for pi and Node. No logic.
└── extension/    Wires the core to pi: the runner, the workspace, previews and tools.
skills/
├── ast-grep-usage/       Patterns, rules and the preview/apply workflow.
└── ast-grep-lint-rules/  Writing project rules for ast_grep_scan.
test/
├── core/         Unit tests of the core modules.
└── integration/  The tools against a fake pi and the real ast-grep binary.
```

Dependencies only point downwards: `extension` uses `core` and `bindings`; `core` and `bindings` never use `extension`; `core` never uses `bindings`.

### Core

| Module | Responsibility |
|---|---|
| `Json` | Typed field access, parsing and building of JSON values |
| `Config` | The `astGrep` settings, decoded into a record with defaults |
| `Paths` | Strips `@` from path arguments and checks that a path is inside a root |
| `Query` | Decodes tool parameters into requests |
| `Command` | Builds the ast-grep argument arrays |
| `Outcome` | Reads stdout and stderr of ast-grep into items, a warning or a failure |
| `Match` | Decodes one ast-grep JSON item: position, text, replacement, finding |
| `Utf8` | Converts UTF-8 byte offsets into string indices |
| `Plan` | Groups replacements by file, drops overlaps and rewrites a file content |
| `Format` | The compact texts returned by the tools |

### Bindings

`Pi`, `PiTool` and `Node` declare externals and the records they exchange with JavaScript. They contain no logic beyond small wrappers that turn exceptions into options.

### Extension

| Module | Responsibility |
|---|---|
| `Runner` | Spawns ast-grep without a shell, collects its output, enforces the timeout |
| `Workspace` | Resolves path arguments against the real working directory and refuses the others |
| `Previews` | The only module-level mutable state: single-use preview tokens |
| `Tools` | The four tool definitions, their schemas, descriptions and the prompt guideline |
| `Extension` | Entry point: registers the tools and clears previews at session start |

## Code guidelines

### Keep the core pure

The core is a set of functions from values to values. Effects (pi calls, processes, files) live in `extension/`, through `bindings/`. A function that needs an effect receives its result as an argument: `Plan.rewrite(~content, file)` takes the file content instead of reading it.

### Parse, don't validate

Untrusted input (settings, tool arguments, ast-grep output) is decoded once, at the boundary, into precise types: tool parameters become a `Query.request`, ast-grep output an `Outcome` and `Match.t` values.

### Make illegal states unrepresentable

Prefer variants to booleans and options that depend on each other: a request matches with `Pattern(...)` or `Rule(yaml)`, never both.

### Errors are values

- The core returns `result` or `option` and never raises.
- Error messages name the faulty value.
- In `extension/`, nothing may break pi: every failure becomes an `isError` tool result with a short message.

### Match exhaustively

Never use a wildcard `_` on a variant defined in this project: adding a constructor must break the build where it is not handled.

### Small modules, minimal interfaces

- Every module of `src/` has a `.rei` interface exposing only what other modules use.
- A module has one responsibility, stated by its name.
- Functions stay short; extract a named function rather than nesting.

### Strings

Non-ASCII literals (emoji, accents) are written as `{js|…|js}`: plain Reason strings are byte strings, and Melange would emit them as mojibake.

### No comments

Code explains itself through names and types. Do not add comments; rename or extract instead.

### Formatting

Run `npm run fmt` before committing. The CI rejects unformatted code.

## Tests

- Every core module has a test file named after it: `test/core/Format_test.re`.
- Tests use the public interface (`.rei`) only.
- Prefer `testAll` with a table of cases to repeated tests.
- `test/integration/` loads the extension with `FakePi`, creates a temporary project per test and runs the real `ast-grep` from `node_modules/.bin`.
- A bug fix comes with a test that fails without the fix.

## Workflow

- Version control uses [jj](https://jj-vcs.github.io/jj/).
- Commits follow [Conventional Commits](https://www.conventionalcommits.org/): `feat:`, `fix:`, `refactor:`, `test:`, `docs:`, `chore:`.
- A commit that completes an issue ends with `Closes #<number>`.
- Each commit builds, is formatted and passes the tests.
