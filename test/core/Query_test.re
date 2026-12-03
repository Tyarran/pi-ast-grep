open Jest;
open Expect;

let target: Query.target = {
  paths: ["."],
  json: false,
};

describe("Query.decodeSearch", () => {
  testAll(
    "decodes valid requests",
    [
      (
        {|{"pattern": "f($A)"}|},
        {
          Query.matcher:
            Pattern({
              pattern: "f($A)",
              lang: None,
              rewrite: None,
            }),
          target,
        },
      ),
      (
        {|{"pattern": "f($A)", "lang": "ts", "paths": ["src", "lib"], "json": true}|},
        {
          matcher:
            Pattern({
              pattern: "f($A)",
              lang: Some("ts"),
              rewrite: None,
            }),
          target: {
            paths: ["src", "lib"],
            json: true,
          },
        },
      ),
      (
        {|{"rule": "id: x", "paths": "src"}|},
        {
          matcher: Rule("id: x"),
          target: {
            paths: ["src"],
            json: false,
          },
        },
      ),
      (
        {|{"rule": "id: x", "paths": []}|},
        {
          matcher: Rule("id: x"),
          target,
        },
      ),
    ],
    ((text, expected)) =>
    expect(Query.decodeSearch(Helpers.json(text)))
    |> toEqual(Ok(expected))
  );

  testAll(
    "rejects invalid requests",
    [
      ({|{}|}, "pattern or rule is required"),
      (
        {|{"pattern": "a", "rule": "b"}|},
        "give either pattern or rule, not both",
      ),
      ({|{"pattern": ""}|}, "pattern must be a non-empty string"),
      (
        {|{"pattern": "a", "rewrite": "b"}|},
        "rewrite is only accepted by ast_grep_rewrite_preview",
      ),
      (
        {|{"rule": "a", "lang": "ts"}|},
        "lang only applies to pattern; put language in the rule",
      ),
      (
        {|{"pattern": "a", "paths": [1]}|},
        "paths must be an array of strings",
      ),
      ({|{"pattern": "a", "json": "yes"}|}, "json must be a boolean"),
    ],
    ((text, expected)) =>
    expect(Query.decodeSearch(Helpers.json(text)))
    |> toEqual(Error(expected))
  );
});

describe("Query.decodeRewrite", () => {
  test("requires rewrite with pattern", () =>
    expect(Query.decodeRewrite(Helpers.json({|{"pattern": "a"}|})))
    |> toEqual(Error("rewrite is required with pattern"))
  );

  test("rejects rewrite with rule", () =>
    expect(
      Query.decodeRewrite(Helpers.json({|{"rule": "a", "rewrite": "b"}|})),
    )
    |> toEqual(Error("rewrite only applies to pattern; put fix in the rule"))
  );

  test("accepts pattern and rewrite", () =>
    expect(
      Query.decodeRewrite(
        Helpers.json({|{"pattern": "a", "rewrite": "b"}|}),
      ),
    )
    |> toEqual(
         Ok(
           {
             matcher:
               Pattern({
                 pattern: "a",
                 lang: None,
                 rewrite: Some("b"),
               }),
             target,
           }: Query.request,
         ),
       )
  );
});

describe("Query.decodeToken", () =>
  testAll(
    "reads the token",
    [
      ({|{"token": "rw_1"}|}, Ok("rw_1")),
      ({|{}|}, Error("token is required")),
      ({|{"token": 3}|}, Error("token must be a non-empty string")),
    ],
    ((text, expected)) =>
    expect(Query.decodeToken(Helpers.json(text))) |> toEqual(expected)
  )
);
