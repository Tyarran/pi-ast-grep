type childProcess;

type readable;

type timer;

type spawnOptions = {
  cwd: string,
  stdio: array(string),
};

let spawn: (string, array(string), spawnOptions) => childProcess;

let stdout: childProcess => readable;

let stderr: childProcess => readable;

let setEncoding: (readable, string) => unit;

let onData: (readable, string => unit) => unit;

let onClose: (childProcess, Js.Null.t(int) => unit) => unit;

let onError: (childProcess, Js.Exn.t => unit) => unit;

let kill: (childProcess, string) => unit;

let errorCode: Js.Exn.t => option(string);

let setTimeout: (unit => unit, int) => timer;

let clearTimeout: timer => unit;

let resolvePath: (string, string) => string;

let realpath: string => option(string);

let readText: string => option(string);

let writeText: (string, string) => bool;

let randomToken: unit => string;
