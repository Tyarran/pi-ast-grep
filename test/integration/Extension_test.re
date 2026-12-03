open Jest;
open Expect;

module Helpers = {
  let lines = parts => String.concat("\n", parts);
  let json = Js.Json.parseExn;
};

let source = {js|const é = "café";
console.log("😀", é)
console.log(x)
|js};

let lintRule = {|id: no-console
language: TypeScript
severity: warning
message: no console
rule:
  pattern: console.log($$$A)
|};

let session = (~binary=FakePi.binary, files) => {
  let root = FakePi.project(files);
  let fake = FakePi.create(~binary, ~cwd=root);
  Extension.activate(FakePi.api(fake));
  FakePi.emit(fake, "session_start");
  (fake, root);
};

let params = Js.Json.parseExn;

let expectResult = (promise, expected) =>
  promise
  |> Js.Promise.then_((result: FakePi.result) =>
       Js.Promise.resolve(
         expect((result.isError, result.text)) |> toEqual(expected),
       )
     );

let tokenOf = text => {
  let start = Js.String.indexOf(~search="rw_", text);
  Js.String.slice(~start, ~end_=start + 9, text);
};

describe("registration", () => {
  test("registers the four tools", () => {
    let (fake, _) = session([||]);
    expect(FakePi.toolNames(fake))
    |> toEqual([|
         "ast_grep_apply",
         "ast_grep_rewrite_preview",
         "ast_grep_scan",
         "ast_grep_search",
       |]);
  });

  test("adds the guideline to the search tool", () => {
    let (fake, _) = session([||]);
    expect(Array.length(FakePi.guidelines(fake, "ast_grep_search")))
    |> toEqual(1);
  });
});

describe("ast_grep_search", () => {
  testPromise("finds matches with a pattern", () => {
    let (fake, _) = session([|("src/a.ts", source)|]);
    expectResult(
      FakePi.execute(
        fake,
        "ast_grep_search",
        params({|{"pattern": "console.log($$$A)"}|}),
      ),
      (
        false,
        Helpers.lines([
          "src/a.ts",
          {js|  2:1  console.log("😀", é)|js},
          "  3:1  console.log(x)",
          "2 matches / 1 file",
        ]),
      ),
    );
  });

  testPromise("finds matches with an inline rule", () => {
    let (fake, _) = session([|("a.ts", source)|]);
    expectResult(
      FakePi.execute(
        fake,
        "ast_grep_search",
        params(
          {|{"rule": "id: x\nlanguage: TypeScript\nrule:\n  pattern: console.log(x)"}|},
        ),
      ),
      (
        false,
        Helpers.lines(["a.ts", "  3:1  console.log(x)", "1 match / 1 file"]),
      ),
    );
  });

  testPromise("returns valid JSON with json: true", () => {
    let (fake, _) = session([|("src/a.ts", source)|]);
    FakePi.execute(
      fake,
      "ast_grep_search",
      params({|{"pattern": "console.log($$$A)", "json": true}|}),
    )
    |> Js.Promise.then_((result: FakePi.result) =>
         Js.Promise.resolve(
           expect((
             result.isError,
             Json.parse(result.text)
             |> Option.bind(_, Json.array(_, "items"))
             |> Option.map(Array.length),
           ))
           |> toEqual((false, Some(2))),
         )
       );
  });

  testPromise("refuses a path that does not exist", () => {
    let (fake, _) = session([|("a.ts", source)|]);
    expectResult(
      FakePi.execute(
        fake,
        "ast_grep_search",
        params({|{"pattern": "x", "paths": ["a.ts", "missing.ts"]}|}),
      ),
      (true, "path not found: missing.ts"),
    );
  });

  testPromise("refuses paths outside the working directory", () => {
    let (fake, _) = session([|("a.ts", source)|]);
    expectResult(
      FakePi.execute(
        fake,
        "ast_grep_search",
        params({|{"pattern": "x", "paths": ["../"]}|}),
      ),
      (true, "path outside the working directory: ../"),
    );
  });

  testPromise("reports a missing binary", () => {
    let (fake, _) =
      session(~binary="ast-grep-missing", [|("a.ts", source)|]);
    expectResult(
      FakePi.execute(fake, "ast_grep_search", params({|{"pattern": "x"}|})),
      (true, "ast-grep not found (ast-grep-missing)"),
    );
  });

  testPromise("reports an invalid rule", () => {
    let (fake, _) = session([|("a.ts", source)|]);
    FakePi.execute(fake, "ast_grep_search", params({|{"rule": "id: x"}|}))
    |> Js.Promise.then_((result: FakePi.result) =>
         Js.Promise.resolve(
           expect((
             result.isError,
             Js.String.startsWith(
               ~prefix="Error: Cannot parse rule",
               result.text,
             ),
           ))
           |> toEqual((true, true)),
         )
       );
  });
});

describe("ast_grep_scan", () => {
  testPromise("runs the project rules", () => {
    let (fake, _) =
      session([|
        ("sgconfig.yml", "ruleDirs: [rules]\n"),
        ("rules/no-console.yml", lintRule),
        ("a.ts", source),
      |]);
    expectResult(
      FakePi.execute(fake, "ast_grep_scan", params("{}")),
      (
        false,
        Helpers.lines([
          "a.ts:2:1  warning  no-console  no console",
          "a.ts:3:1  warning  no-console  no console",
          "2 findings / 1 file",
        ]),
      ),
    );
  });

  testPromise("reports error-level findings without the CLI notice", () => {
    let (fake, _) =
      session([|
        ("sgconfig.yml", "ruleDirs: [rules]\n"),
        (
          "rules/no-console.yml",
          Js.String.replace(
            ~search="severity: warning",
            ~replacement="severity: error",
            lintRule,
          ),
        ),
        ("a.ts", source),
      |]);
    expectResult(
      FakePi.execute(fake, "ast_grep_scan", params("{}")),
      (
        false,
        Helpers.lines([
          "a.ts:2:1  error  no-console  no console",
          "a.ts:3:1  error  no-console  no console",
          "2 findings / 1 file",
        ]),
      ),
    );
  });

  testPromise("says when there is no configuration", () => {
    let (fake, _) = session([|("a.ts", source)|]);
    expectResult(
      FakePi.execute(fake, "ast_grep_scan", params("{}")),
      (false, Format.noConfig),
    );
  });
});

describe("rewrite", () => {
  let rewrite = {|{"pattern": "console.log($$$A)", "rewrite": "log($$$A)"}|};

  testPromise("previews without writing, then applies", () => {
    let (fake, root) =
      session([|("a.ts", source), ("b.ts", "console.log(1)\n")|]);
    FakePi.execute(fake, "ast_grep_rewrite_preview", params(rewrite))
    |> Js.Promise.then_((preview: FakePi.result) => {
         let untouched = FakePi.read(root, "a.ts") == source;
         FakePi.execute(
           fake,
           "ast_grep_apply",
           Helpers.json("{\"token\": \"" ++ tokenOf(preview.text) ++ "\"}"),
         )
         |> Js.Promise.then_((applied: FakePi.result) =>
              Js.Promise.resolve(
                expect((
                  untouched,
                  applied.text,
                  FakePi.read(root, "a.ts"),
                  FakePi.read(root, "b.ts"),
                ))
                |> toEqual((
                     true,
                     {js|✅ 3 changes / 2 files written|js},
                     {js|const é = "café";
log("😀", é)
log(x)
|js},
                     "log(1)\n",
                   )),
              )
            );
       });
  });

  testPromise(
    "skips files modified since the preview and consumes the token", () => {
    let (fake, root) =
      session([|("a.ts", source), ("b.ts", "console.log(1)\n")|]);
    FakePi.execute(fake, "ast_grep_rewrite_preview", params(rewrite))
    |> Js.Promise.then_((preview: FakePi.result) => {
         FakePi.write(root, "b.ts", "console.log(2)\n");
         let token =
           Helpers.json("{\"token\": \"" ++ tokenOf(preview.text) ++ "\"}");
         FakePi.execute(fake, "ast_grep_apply", token)
         |> Js.Promise.then_((first: FakePi.result) =>
              FakePi.execute(fake, "ast_grep_apply", token)
              |> Js.Promise.then_((second: FakePi.result) =>
                   Js.Promise.resolve(
                     expect((
                       first.text,
                       FakePi.read(root, "b.ts"),
                       second.isError,
                     ))
                     |> toEqual((
                          Helpers.lines([
                            {js|✅ 2 changes / 1 file written|js},
                            {js|⚠️ skipped (modified since preview): b.ts|js},
                          ]),
                          "console.log(2)\n",
                          true,
                        )),
                   )
                 )
            );
       });
  });

  testPromise("says when nothing changes", () => {
    let (fake, _) = session([|("a.ts", "let a = 1\n")|]);
    expectResult(
      FakePi.execute(fake, "ast_grep_rewrite_preview", params(rewrite)),
      (false, "no changes"),
    );
  });

  testPromise("says when the rewrite leaves the code unchanged", () => {
    let (fake, root) = session([|("a.ts", source)|]);
    FakePi.execute(
      fake,
      "ast_grep_rewrite_preview",
      params(
        {|{"pattern": "console.log($$$A)", "rewrite": "console.log($$$A)"}|},
      ),
    )
    |> Js.Promise.then_((result: FakePi.result) =>
         Js.Promise.resolve(
           expect((result.isError, result.text, FakePi.read(root, "a.ts")))
           |> toEqual((false, "no changes", source)),
         )
       );
  });
});
