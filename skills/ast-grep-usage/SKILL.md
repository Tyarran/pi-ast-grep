---
name: ast-grep-usage
description: How to use the ast_grep_* tools of pi-ast-grep for structural code search and mass refactors (patterns, metavariables, inline YAML rules, preview then apply). Use before searching or rewriting code by syntax with ast_grep_search, ast_grep_rewrite_preview or ast_grep_apply.
---

# ast-grep usage

pi-ast-grep exposes the ast-grep CLI as four tools. They only accept paths inside the working directory.

| Tool | Use it to |
|---|---|
| `ast_grep_search` | Find code by syntax: calls, definitions, shapes |
| `ast_grep_rewrite_preview` | Compute a rewrite without writing; returns a token and a diff |
| `ast_grep_apply` | Write exactly what a preview showed, by token |
| `ast_grep_scan` | Run the project lint rules (see the `ast-grep-lint-rules` skill) |

Prefer them to text search when the shape of the code matters: a call with any arguments, a function containing something, an import of a given name. Text search stays fine for comments, strings and identifiers in any context.

## Patterns

A pattern is **valid code** of the target language, with metavariables:

| Syntax | Matches |
|---|---|
| `$A` | exactly one node (an expression, an identifier, a statement) |
| `$$$ARGS` | zero or more nodes (arguments, statements, parameters) |
| `$_` | one node, not captured |
| same name twice (`$A == $A`) | the same code at both places |

Examples:

- `console.log($$$ARGS)`: every `console.log` call, whatever its arguments; `console.log($A)` only matches calls with one argument.
- `def $NAME($$$PARAMS): $$$BODY` (python): every function definition.
- `useEffect($FN, [])`: effects with an empty dependency array.

`lang` is optional: without it, ast-grep parses the pattern in the language of each file. Give it when the pattern is ambiguous or the paths mix languages (`ts`, `tsx`, `js`, `python`, `rust`, `go`, `java`, ...).

A pattern that does not parse as code matches nothing; the tool then shows ast-grep's warning (`Pattern contains an ERROR node`). Make the pattern a complete expression or statement: `foo($A)` rather than `foo($A`, `class $C { $$$BODY }` rather than `class $C`.

## Inline YAML rules

Use `rule` instead of `pattern` when the match depends on the context. The rule is a full ast-grep rule document; `id` and `language` are required:

```yaml
id: await-in-loop
language: TypeScript
rule:
  pattern: await $CALL
  inside:
    any:
      - kind: for_statement
      - kind: while_statement
    stopBy: end
```

| Key | Meaning |
|---|---|
| `pattern`, `kind`, `regex` | atomic matchers (`kind` is a tree-sitter node type) |
| `inside` / `has` | the node is inside / contains a node matching the sub-rule |
| `precedes` / `follows` | sibling order |
| `stopBy: end` | search all ancestors or descendants, not only the direct ones |
| `all`, `any`, `not` | combine rules |
| `fix` | the replacement, used by `ast_grep_rewrite_preview` |
| `constraints` | restrict a metavariable: `constraints: {A: {regex: "^use"}}` |

Several rules can be separated by `---`.

## Rewrites: preview, then apply

1. `ast_grep_rewrite_preview` with `pattern` + `rewrite` (metavariables are reused: `console.log($$$A)` → `logger.debug($$$A)`), or with a `rule` that has a `fix`. Nothing is written.
2. Read the diff. If it is wrong, preview again with another pattern.
3. `ast_grep_apply` with the returned `token`.

- A token is **single-use**: it is consumed by the first apply, even when it fails.
- Apply is **partial**: files modified since the preview are skipped and listed, the others are written. Preview again on the skipped files to finish.
- Overlapping matches (a match inside another) are not rewritten in the same pass; the preview says how many. Apply, then preview again.
- After applying, check the result yourself (LSP diagnostics, tests): the tool does not.

## Output

- Search: matches grouped by file, `line:column` (1-based) and the first line of the matched code.
- Preview: the token, the counts, then `- before` / `+ after` per change.
- Results beyond the `maxResults` setting are cut and reported as `+N not shown`: narrow `paths` or the pattern.
- `json: true` returns ast-grep's raw JSON (metavariable captures, byte offsets) when the compact output is not enough, as one object: `items` (the ast-grep items, up to `maxResults`), plus `token` for a preview, `notShown` and `warning` when they apply.
