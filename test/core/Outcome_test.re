open Jest;
open Expect;

describe("Outcome.interpret", () => {
  test("parses matches", () =>
    expect(Outcome.interpret(~stdout={|[{"a": 1}]|}, ~stderr=""))
    |> toEqual(
         Ok(
           {
             items: [|Helpers.json({|{"a": 1}|})|],
             warning: None,
           }: Outcome.success,
         ),
       )
  );

  test("keeps stderr as a warning", () =>
    expect(Outcome.interpret(~stdout="[]", ~stderr="Warning: ERROR node\n"))
    |> toEqual(
         Ok(
           {
             items: [||],
             warning: Some("Warning: ERROR node"),
           }: Outcome.success,
         ),
       )
  );

  test("drops the scan notice about error-level findings", () =>
    expect(
      Outcome.interpret(
        ~stdout={|[{"a": 1}]|},
        ~stderr=
          "Error: 2 error(s) found in code.\nHelp: Scan succeeded and found error level diagnostics in the codebase.\n",
      ),
    )
    |> toEqual(
         Ok(
           {
             items: [|Helpers.json({|{"a": 1}|})|],
             warning: None,
           }: Outcome.success,
         ),
       )
  );

  test("keeps the other warnings next to the scan notice", () =>
    expect(
      Outcome.interpret(
        ~stdout="[]",
        ~stderr=
          "Warning: x\nError: 1 error(s) found in code.\nHelp: Scan succeeded and found error level diagnostics in the codebase.\n",
      ),
    )
    |> toEqual(
         Ok(
           {
             items: [||],
             warning: Some("Warning: x"),
           }: Outcome.success,
         ),
       )
  );

  test("detects a missing configuration", () =>
    expect(
      Outcome.interpret(
        ~stdout="",
        ~stderr="Error: No ast-grep project configuration is found.",
      ),
    )
    |> toEqual(Error(Outcome.NoConfig))
  );

  test("reports other failures", () =>
    expect(
      Outcome.interpret(~stdout="", ~stderr="Error: Cannot parse rule\n"),
    )
    |> toEqual(Error(Outcome.Failed("Error: Cannot parse rule")))
  );

  test("reports a silent failure", () =>
    expect(Outcome.interpret(~stdout="", ~stderr=""))
    |> toEqual(Error(Outcome.Failed("ast-grep exited without output")))
  );
});
