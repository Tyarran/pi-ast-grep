open Jest;
open Expect;

let matches =
  Helpers.decoded([
    Helpers.item(
      ~file="src/foo.ts",
      ~line=11,
      ~column=4,
      ~text="console.log(user)",
      (),
    ),
    Helpers.item(
      ~file="src/foo.ts",
      ~line=47,
      ~column=2,
      ~text="console.log(a,\n b)",
      (),
    ),
    Helpers.item(
      ~file="src/bar.ts",
      ~line=6,
      ~text={js|console.log("é")|js},
      (),
    ),
  ]);

describe("Format.search", () => {
  test("groups matches by file", () =>
    expect(Format.search(~max=100, ~warning=None, matches))
    |> toEqual(
         Helpers.lines([
           "src/bar.ts",
           {js|  7:1   console.log("é")|js},
           "src/foo.ts",
           "  12:5  console.log(user)",
           {js|  48:3  console.log(a, …|js},
           "3 matches / 2 files",
         ]),
       )
  );

  test("truncates", () =>
    expect(Format.search(~max=1, ~warning=None, matches))
    |> toEqual(
         Helpers.lines([
           "src/bar.ts",
           {js|  7:1  console.log("é")|js},
           "3 matches / 2 files",
           "+2 not shown",
         ]),
       )
  );

  test("says when nothing matches and keeps the warning", () =>
    expect(Format.search(~max=10, ~warning=Some("Warning: x"), [||]))
    |> toEqual(Helpers.lines(["no matches", "", "Warning: x"]))
  );
});

describe("Format.scan", () => {
  let findings =
    Helpers.decoded([
      Helpers.item(
        ~file="a.ts",
        ~line=1,
        ~column=2,
        ~rule=("no-log", "warning", "no console"),
        (),
      ),
      Helpers.item(~file="b.ts", ~rule=("x", "hint", ""), ()),
    ]);

  test("prints one line per finding", () =>
    expect(Format.scan(~max=10, ~warning=None, findings))
    |> toEqual(
         Helpers.lines([
           "a.ts:2:3  warning  no-log  no console",
           "b.ts:1:1  hint  x",
           "2 findings / 2 files",
         ]),
       )
  );

  test("says when nothing is found", () =>
    expect(Format.scan(~max=10, ~warning=None, [||]))
    |> toEqual("no findings")
  );
});

describe("Format.raw", () => {
  test("wraps the items in an object", () =>
    expect(
      Format.raw(
        ~max=10,
        ~token=None,
        ~warning=None,
        Helpers.items({|[{"a":1},{"b":2}]|}),
      ),
    )
    |> toEqual({|{"items":[{"a":1},{"b":2}]}|})
  );

  test("reports hidden items and the warning as fields", () =>
    expect(
      Format.raw(
        ~max=1,
        ~token=None,
        ~warning=Some("Warning: x"),
        Helpers.items({|[{"a":1},{"b":2}]|}),
      ),
    )
    |> toEqual({|{"items":[{"a":1}],"notShown":1,"warning":"Warning: x"}|})
  );

  test("puts the preview token first", () =>
    expect(
      Format.raw(
        ~max=10,
        ~token=Some("rw_1"),
        ~warning=None,
        Helpers.items({|[{"a":1}]|}),
      ),
    )
    |> toEqual({|{"token":"rw_1","items":[{"a":1}]}|})
  );
});

describe("Format.preview", () => {
  let plan =
    Plan.build(
      Helpers.decoded([
        Helpers.item(
          ~file="src/foo.ts",
          ~line=11,
          ~text="console.log(user)",
          ~replacement=("logger.debug(user)", 0, 17),
          (),
        ),
        Helpers.item(
          ~file="src/foo.ts",
          ~line=20,
          ~text="console.log(a)",
          ~replacement=("logger.debug(a,\n b)", 30, 44),
          (),
        ),
        Helpers.item(
          ~file="src/bar.ts",
          ~line=1,
          ~text="console.log(b)",
          ~replacement=("logger.debug(b)", 0, 14),
          (),
        ),
      ]),
    );

  test("prints a mini diff with the token", () =>
    expect(Format.preview(~max=10, ~token="rw_1", ~warning=None, plan))
    |> toEqual(
         Helpers.lines([
           "token: rw_1  (3 changes / 2 files)",
           "src/bar.ts",
           "  2: - console.log(b)",
           "     + logger.debug(b)",
           "src/foo.ts",
           "  12: - console.log(user)",
           "      + logger.debug(user)",
           "  21: - console.log(a)",
           "      + logger.debug(a,",
           "         b)",
         ]),
       )
  );

  test("truncates changes", () =>
    expect(Format.preview(~max=1, ~token="rw_1", ~warning=None, plan))
    |> toEqual(
         Helpers.lines([
           "token: rw_1  (3 changes / 2 files)",
           "src/bar.ts",
           "  2: - console.log(b)",
           "     + logger.debug(b)",
           "+2 not shown",
         ]),
       )
  );
});

describe("Format.applied", () => {
  test("lists written and skipped files", () =>
    expect(
      Format.applied(
        ~written=[("a.ts", 2), ("b.ts", 1)],
        ~skipped=["c.ts"],
      ),
    )
    |> toEqual(
         Helpers.lines([
           {js|✅ 3 changes / 2 files written|js},
           {js|⚠️ skipped (modified since preview): c.ts|js},
         ]),
       )
  );

  test("says when nothing was written", () =>
    expect(Format.applied(~written=[], ~skipped=["a.ts"]))
    |> toEqual(
         Helpers.lines([
           {js|⚠️ nothing written|js},
           {js|⚠️ skipped (modified since preview): a.ts|js},
         ]),
       )
  );
});
