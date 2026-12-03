open Jest;
open Expect;

let fromCli = {|[{"text":"console.log(user)","range":{"byteOffset":{"start":16,"end":33},"start":{"line":1,"column":2},"end":{"line":1,"column":19}},"file":"a.ts","lines":"  console.log(user)","replacement":"logger.debug(user)","replacementOffsets":{"start":16,"end":33},"language":"TypeScript"},
{"text":"console.log(x)","range":{"byteOffset":{"start":36,"end":50},"start":{"line":2,"column":2},"end":{"line":2,"column":16}},"file":"a.ts","ruleId":"no-log","severity":"warning","note":null,"message":"no console"},
{"text":"broken"}]|};

describe("Match.decodeAll", () =>
  test("decodes matches, replacements and findings", () =>
    expect(Helpers.matches(fromCli))
    |> toEqual([|
         {
           Match.file: "a.ts",
           start: {
             line: 1,
             column: 2,
           },
           text: "console.log(user)",
           replacement:
             Some({
               text: "logger.debug(user)",
               startByte: 16,
               endByte: 33,
             }),
           finding: None,
         },
         {
           file: "a.ts",
           start: {
             line: 2,
             column: 2,
           },
           text: "console.log(x)",
           replacement: None,
           finding:
             Some({
               ruleId: "no-log",
               severity: "warning",
               message: "no console",
             }),
         },
       |])
  )
);

describe("Match.decodeAll order", () =>
  test("sorts by file, line and column", () =>
    expect(
      Helpers.decoded([
        Helpers.item(~file="b.ts", ~line=0, ()),
        Helpers.item(~file="a.ts", ~line=3, ~column=1, ()),
        Helpers.item(~file="a.ts", ~line=3, ~column=0, ()),
        Helpers.item(~file="a.ts", ~line=1, ()),
      ])
      |> Array.map((item: Match.t) =>
           (item.file, item.start.line, item.start.column)
         ),
    )
    |> toEqual([|
         ("a.ts", 1, 0),
         ("a.ts", 3, 0),
         ("a.ts", 3, 1),
         ("b.ts", 0, 0),
       |])
  )
);
