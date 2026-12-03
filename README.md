# pi-ast-grep

A [pi](https://pi.dev) extension that gives the agent [ast-grep](https://ast-grep.github.io): structural code search, mass refactors and project lint, without shell access and with a compact output.

## Requirements

- The `ast-grep` CLI (0.51 or later) on the `PATH`, or its path in the settings. Install it with your package manager, `cargo install ast-grep` or `npm i -g @ast-grep/cli`.
- pi with Node.js 22.19 or later.

## Installation

Clone the repository, build it, and reference it from `~/.pi/agent/settings.json`:

```sh
git clone https://github.com/Tyarran/pi-ast-grep.git ~/Projects/pi-ast-grep
cd ~/Projects/pi-ast-grep
mise install
opam switch create . 5.5.0 --deps-only -y
npm ci
eval $(opam env) && dune build
```

```json
{
  "packages": ["../../Projects/pi-ast-grep"]
}
```

## Tools

| Tool | Parameters | Effect |
|---|---|---|
| `ast_grep_search` | `pattern` (+ `lang`) or `rule`, `paths`, `json` | Structural search |
| `ast_grep_rewrite_preview` | `pattern` + `rewrite` (+ `lang`) or `rule` with `fix`, `paths`, `json` | Computes a rewrite, writes nothing, returns a single-use token |
| `ast_grep_apply` | `token` | Writes the previewed changes; files modified since the preview are skipped |
| `ast_grep_scan` | `paths`, `json` | Runs the project rules from `sgconfig.yml` |

Every path must stay inside the working directory of the session. `rule` is an inline YAML ast-grep rule, for matches that depend on the context (`inside`, `has`, `not`, ...).

Search:

```
src/foo.ts
  12:5  console.log(user)
  48:3  console.log(a, b)
src/bar.ts
  7:1   console.log("x")
3 matches / 2 files
```

Rewrite preview, then apply:

```
token: rw_7f3a9c  (2 changes / 1 file)
src/foo.ts
  12: - console.log(user)
      + logger.debug(user)
  48: - console.log(a, b)
      + logger.debug(a, b)
```

```
✅ 2 changes / 1 file written
```

Scan:

```
src/foo.ts:12:5  warning  no-console  Use the logger
1 finding / 1 file
```

`json: true` returns ast-grep's raw JSON instead, wrapped in an object: `{"token": "rw_…", "items": [...], "notShown": 12, "warning": "..."}`. `items` holds ast-grep's JSON items, at most `maxResults` of them; `token` (preview only), `notShown` and `warning` are present only when they apply. The extension also ships two skills, `ast-grep-usage` and `ast-grep-lint-rules`, and adds one line to the system prompt pointing the agent to these tools.

## Configuration

In pi `settings.json`:

```json
{
  "astGrep": {
    "binary": "ast-grep",
    "maxResults": 100,
    "timeoutSeconds": 30
  }
}
```

| Key | Default | Meaning |
|---|---|---|
| `binary` | `ast-grep` | Command or path of the ast-grep CLI |
| `maxResults` | `100` | Matches, findings or changes shown before `+N not shown` |
| `timeoutSeconds` | `30` | Time after which ast-grep is killed |

## License

MIT
