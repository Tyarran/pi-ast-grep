open Jest;
open Expect;

describe("Paths.within", () =>
  testAll(
    "keeps paths inside the root",
    [
      ("/project", Some(".")),
      ("/project/src/a.ts", Some("src/a.ts")),
      ("/project-other/a.ts", None),
      ("/elsewhere", None),
      ("/", None),
    ],
    ((path, expected)) =>
    expect(Paths.within(~root="/project", path)) |> toEqual(expected)
  )
);

describe("Paths.within at the filesystem root", () =>
  test("accepts every absolute path", () =>
    expect(Paths.within(~root="/", "/etc/hosts"))
    |> toEqual(Some("etc/hosts"))
  )
);

describe("Paths.normalizeArgument", () =>
  testAll(
    "strips a leading @",
    [("@src/a.ts", "src/a.ts"), ("src/a.ts", "src/a.ts"), ("", "")],
    ((path, expected)) =>
    expect(Paths.normalizeArgument(path)) |> toEqual(expected)
  )
);
