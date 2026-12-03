open Jest;
open Expect;

describe("Config.decode", () => {
  testAll(
    "reads the astGrep settings",
    [
      ({|{}|}, Config.default),
      ({|{"astGrep": true}|}, Config.default),
      (
        {|{"astGrep": {"binary": "sg", "maxResults": 5, "timeoutSeconds": 2}}|},
        {
          binary: "sg",
          maxResults: 5,
          timeoutSeconds: 2,
        },
      ),
      (
        {|{"astGrep": {"binary": " ", "maxResults": 0, "timeoutSeconds": 2.5}}|},
        Config.default,
      ),
      ({|{"astGrep": {"maxResults": "10"}}|}, Config.default),
    ],
    ((text, expected)) =>
    expect(Config.decode(Helpers.settings(text))) |> toEqual(expected)
  );

  test("defaults", () =>
    expect(Config.default)
    |> toEqual(
         {
           binary: "ast-grep",
           maxResults: 100,
           timeoutSeconds: 30,
         }: Config.t,
       )
  );
});
