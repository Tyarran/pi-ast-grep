type t = {
  root: string,
  paths: list(string),
};

let resolve: (~cwd: string, list(string)) => result(t, string);

let absolute: (t, string) => string;
