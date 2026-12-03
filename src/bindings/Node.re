type childProcess;

type readable;

type timer;

type spawnOptions = {
  cwd: string,
  stdio: array(string),
};

[@mel.module "node:child_process"]
external spawn: (string, array(string), spawnOptions) => childProcess =
  "spawn";

[@mel.get] external stdout: childProcess => readable = "stdout";

[@mel.get] external stderr: childProcess => readable = "stderr";

[@mel.send] external setEncoding: (readable, string) => unit = "setEncoding";

[@mel.send]
external onData: (readable, [@mel.as "data"] _, string => unit) => unit = "on";

[@mel.send]
external onClose:
  (childProcess, [@mel.as "close"] _, Js.Null.t(int) => unit) => unit =
  "on";

[@mel.send]
external onError: (childProcess, [@mel.as "error"] _, Js.Exn.t => unit) => unit =
  "on";

[@mel.send] external killRaw: (childProcess, string) => bool = "kill";

let kill = (child, signalName) =>
  try(ignore(killRaw(child, signalName))) {
  | _ => ()
  };

[@mel.get] [@mel.return undefined_to_opt]
external errorCode: Js.Exn.t => option(string) = "code";

external setTimeout: (unit => unit, int) => timer = "setTimeout";

external clearTimeout: timer => unit = "clearTimeout";

[@mel.module "node:path"]
external resolvePath: (string, string) => string = "resolve";

[@mel.module "node:fs"]
external realpathSync: string => string = "realpathSync";

[@mel.module "node:fs"]
external readFileSync: (string, [@mel.as "utf8"] _) => string = "readFileSync";

[@mel.module "node:fs"]
external writeFileSync: (string, string, [@mel.as "utf8"] _) => unit =
  "writeFileSync";

[@mel.module "node:crypto"]
external randomBytes: int => Js.Json.t = "randomBytes";

[@mel.send]
external toHex: (Js.Json.t, [@mel.as "hex"] _) => string = "toString";

let realpath = path =>
  try(Some(realpathSync(path))) {
  | _ => None
  };

let readText = path =>
  try(Some(readFileSync(path))) {
  | _ => None
  };

let writeText = (path, text) =>
  try(
    {
      writeFileSync(path, text);
      true;
    }
  ) {
  | _ => false
  };

let randomToken = () => toHex(randomBytes(3));
