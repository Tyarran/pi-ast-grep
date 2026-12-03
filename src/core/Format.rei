let search: (~max: int, ~warning: option(string), array(Match.t)) => string;

let scan: (~max: int, ~warning: option(string), array(Match.t)) => string;

let raw:
  (
    ~max: int,
    ~token: option(string),
    ~warning: option(string),
    array(Js.Json.t)
  ) =>
  string;

let preview:
  (~max: int, ~token: string, ~warning: option(string), Plan.t) => string;

let noChanges: (~warning: option(string), Plan.t) => string;

let applied:
  (~written: list((string, int)), ~skipped: list(string)) => string;

let noConfig: string;

let failure: Outcome.failure => string;
