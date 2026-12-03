type failure =
  | NoConfig
  | Failed(string);

type success = {
  items: array(Js.Json.t),
  warning: option(string),
};

let noConfigMarker = "No ast-grep project configuration is found";

let interpret = (~stdout, ~stderr) => {
  let stderr = String.trim(stderr);
  switch (Json.parse(stdout) |> Option.bind(_, Js.Json.decodeArray)) {
  | Some(items) =>
    Ok({
      items,
      warning: stderr == "" ? None : Some(stderr),
    })
  | None when Json.contains(~part=noConfigMarker, stderr) => Error(NoConfig)
  | None =>
    Error(Failed(stderr == "" ? "ast-grep exited without output" : stderr))
  };
};
