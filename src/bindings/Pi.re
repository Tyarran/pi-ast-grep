type api;

[@mel.send] external settings: api => Js.Dict.t(Js.Json.t) = "getSettings";

[@mel.send]
external registerTool: (api, PiTool.definition) => unit = "registerTool";

[@mel.send]
external on:
  (api, [@mel.as "session_start"] _, (Js.Json.t, Js.Json.t) => unit) => unit =
  "on";

let onSessionStart = (pi, handler) =>
  on(pi, (_event, _context) => handler());

[@mel.module "@earendil-works/pi-coding-agent"]
external withFileMutationQueue:
  (string, unit => Js.Promise.t('a)) => Js.Promise.t('a) =
  "withFileMutationQueue";
