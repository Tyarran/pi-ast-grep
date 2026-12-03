type failure =
  | NoConfig
  | Failed(string);

type success = {
  items: array(Js.Json.t),
  warning: option(string),
};

let interpret: (~stdout: string, ~stderr: string) => result(success, failure);
