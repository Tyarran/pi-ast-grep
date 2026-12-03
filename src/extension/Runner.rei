type failure =
  | NotFound(string)
  | TimedOut(int)
  | Crashed(string);

type output = {
  stdout: string,
  stderr: string,
};

let run:
  (~config: Config.t, ~cwd: string, array(string)) =>
  Js.Promise.t(result(output, failure));

let describe: failure => string;
