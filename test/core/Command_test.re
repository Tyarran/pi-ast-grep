open Jest;
open Expect;

describe("Command", () => {
  test("searches with a pattern", () =>
    expect(
      Command.search(
        Pattern({
          pattern: "f($A)",
          lang: Some("ts"),
          rewrite: Some("g($A)"),
        }),
        ["src"],
      ),
    )
    |> toEqual([|
         "run",
         "-p",
         "f($A)",
         "-l",
         "ts",
         "-r",
         "g($A)",
         "--json=compact",
         "--",
         "src",
       |])
  );

  test("searches with an inline rule", () =>
    expect(Command.search(Rule("id: x"), ["."]))
    |> toEqual([|
         "scan",
         "--inline-rules",
         "id: x",
         "--json=compact",
         "--",
         ".",
       |])
  );

  test("scans the project", () =>
    expect(Command.scan(["a", "b"]))
    |> toEqual([|"scan", "--json=compact", "--", "a", "b"|])
  );
});
