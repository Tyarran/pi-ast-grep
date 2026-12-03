open Jest;
open Expect;

describe("Utf8.indicesOfBytes", () =>
  testAll(
    "maps byte offsets to string indices",
    [
      ("abc", [0, 1, 3], [0, 1, 3]),
      ({js|é = 1|js}, [0, 2, 3], [0, 1, 2]),
      ({js|a😀b|js}, [1, 5, 6], [1, 3, 4]),
      ({js|€x|js}, [3, 4], [1, 2]),
      ("ab", [10], [2]),
    ],
    ((text, offsets, expected)) =>
    expect(Utf8.indicesOfBytes(text, offsets)) |> toEqual(expected)
  )
);
