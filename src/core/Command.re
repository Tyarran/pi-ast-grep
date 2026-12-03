let json = "--json=compact";

let optional = (flag, value) =>
  switch (value) {
  | Some(text) => [flag, text]
  | None => []
  };

let search = (matcher: Query.matcher, paths) =>
  (
    switch (matcher) {
    | Pattern({ pattern, lang, rewrite }) =>
      List.concat([
        ["run", "-p", pattern],
        optional("-l", lang),
        optional("-r", rewrite),
        [json, "--"],
        paths,
      ])
    | Rule(rule) =>
      List.concat([["scan", "--inline-rules", rule, json, "--"], paths])
    }
  )
  |> Array.of_list;

let scan = paths => Array.of_list(["scan", json, "--", ...paths]);
