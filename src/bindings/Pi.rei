type api;

let settings: api => Js.Dict.t(Js.Json.t);

let registerTool: (api, PiTool.definition) => unit;

let onSessionStart: (api, unit => unit) => unit;

let withFileMutationQueue:
  (string, unit => Js.Promise.t('a)) => Js.Promise.t('a);
