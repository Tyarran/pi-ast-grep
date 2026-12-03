---
name: ast-grep-lint-rules
description: How to write project lint rules for ast-grep (sgconfig.yml, rule files, schema, severity, fix) and check them with ast_grep_scan. Use when adding, changing or debugging ast-grep rules in a repository.
---

# Writing ast-grep lint rules

`ast_grep_scan` runs the rules of the project: it reads `sgconfig.yml` in the working directory (or a parent) and every rule file of its rule directories. Create and edit these files with `write` and `edit`.

## Layout

```
sgconfig.yml
rules/
├── no-console-log.yml
└── no-await-in-loop.yml
```

`sgconfig.yml`:

```yaml
ruleDirs:
  - rules
```

Optional keys: `testConfigs` (rule tests), `utilDirs` (shared utility rules), `languageGlobs` (map extra extensions to a language).

## A rule file

```yaml
id: no-console-log
language: TypeScript
severity: warning
message: Use the logger instead of console.log
note: console output is lost in production.
files:
  - src/**/*.ts
ignores:
  - src/**/*.test.ts
rule:
  pattern: console.log($$$ARGS)
fix: logger.debug($$$ARGS)
```

| Key | Required | Meaning |
|---|---|---|
| `id` | yes | unique name, shown in each finding |
| `language` | yes | `TypeScript`, `Tsx`, `JavaScript`, `Python`, `Rust`, `Go`, ... |
| `rule` | yes | the matcher: `pattern`, `kind`, `regex`, `inside`, `has`, `all`, `any`, `not`, ... (see the `ast-grep-usage` skill) |
| `severity` | no | `error`, `warning`, `info`, `hint` (default), `off` |
| `message` | no | one line shown with each finding |
| `note` | no | longer explanation |
| `files` / `ignores` | no | globs restricting the files checked |
| `constraints` | no | restrictions on metavariables |
| `fix` | no | replacement, usable through `ast_grep_rewrite_preview` |

One file may hold several rules separated by `---`.

## Workflow

1. Try the matcher first with `ast_grep_search` and an inline `rule` (same YAML, without `severity`/`message` if you like) until it matches exactly the wanted code.
2. Write the rule file under a rule directory; create `sgconfig.yml` if `ast_grep_scan` answers that no configuration was found.
3. Run `ast_grep_scan` on the project or on a few paths and read the findings (`file:line:column  severity  rule-id  message`).
4. To fix findings in bulk, preview the rule's `fix` with `ast_grep_rewrite_preview` (pass the rule inline), then `ast_grep_apply`.

## Pitfalls

- `language` names are case-insensitive but must be an ast-grep language: `ts` and `TypeScript` both work.
- An invalid file makes the whole scan fail with `Cannot parse rule` and the YAML location: fix it first.
- Files ignored by `.gitignore` and hidden files are not scanned.
