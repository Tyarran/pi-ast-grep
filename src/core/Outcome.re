type failure =
  | NoConfig
  | Failed(string);

type success = {
  items: array(Js.Json.t),
  warning: option(string),
};

let noConfigMarker = "No ast-grep project configuration is found";

let scanNotice = [|
  [%re "/^Error: \\d+ error\\(s\\) found in code\\.$/"],
  [%re
    "/^Help: Scan succeeded and found error level diagnostics in the codebase\\.$/"
  ],
|];

let isScanNotice = line =>
  Array.exists(pattern => Js.Re.test(~str=line, pattern), scanNotice);

let withoutScanNotice = stderr =>
  String.split_on_char('\n', stderr)
  |> List.filter(line => !isScanNotice(line))
  |> String.concat("\n")
  |> String.trim;

let interpret = (~stdout, ~stderr) => {
  let stderr = String.trim(stderr);
  switch (Json.parse(stdout) |> Option.bind(_, Js.Json.decodeArray)) {
  | Some(items) =>
    let warning = withoutScanNotice(stderr);
    Ok({
      items,
      warning: warning == "" ? None : Some(warning),
    });
  | None when Json.contains(~part=noConfigMarker, stderr) => Error(NoConfig)
  | None =>
    Error(Failed(stderr == "" ? "ast-grep exited without output" : stderr))
  };
};
