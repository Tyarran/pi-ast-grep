open Jest;
open Expect;

let source = {js|const é = "café";
console.log("😀", é)
console.log(x)
|js};

let plan =
  Plan.build(
    Helpers.decoded([
      Helpers.item(
        ~text={js|console.log("😀", é)|js},
        ~line=1,
        ~replacement=({js|log("😀", é)|js}, 20, 43),
        (),
      ),
      Helpers.item(
        ~text="console.log(x)",
        ~line=2,
        ~replacement=("log(x)", 44, 58),
        (),
      ),
      Helpers.item(~file="b.ts", ~text="x", ()),
    ]),
  );

describe("Plan.build", () => {
  test("keeps files with replacements", () =>
    expect(List.map((file: Plan.file) => file.path, plan.files))
    |> toEqual(["a.ts"])
  );

  test("counts changes", () =>
    expect(Plan.changeCount(plan)) |> toEqual(2)
  );

  test("ignores replacements identical to the matched code", () => {
    let identical =
      Plan.build(
        Helpers.decoded([
          Helpers.item(~text="f(1)", ~replacement=("f(1)", 0, 4), ()),
          Helpers.item(
            ~file="b.ts",
            ~text="g(2)",
            ~replacement=("g(2)", 0, 4),
            (),
          ),
        ]),
      );
    expect((Plan.changeCount(identical), identical.files))
    |> toEqual((0, []));
  });

  test("skips overlapping matches and keeps the outer one", () => {
    let nested =
      Plan.build(
        Helpers.decoded([
          Helpers.item(~text="g(1)", ~replacement=("w(1)", 2, 6), ()),
          Helpers.item(~text="f(g(1))", ~replacement=("w(g(1))", 0, 7), ()),
        ]),
      );
    expect((
      nested.overlapping,
      List.concat_map((file: Plan.file) => file.changes, nested.files)
      |> List.map((change: Plan.change) => change.after),
    ))
    |> toEqual((1, ["w(g(1))"]));
  });
});

describe("Plan.rewrite", () =>
  test("applies byte offsets on multi-byte content", () =>
    expect(Plan.rewrite(~content=source, List.hd(plan.files)))
    |> toEqual({js|const é = "café";
log("😀", é)
log(x)
|js})
  )
);
