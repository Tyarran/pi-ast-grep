type position = {
  line: int,
  column: int,
};

type replacement = {
  text: string,
  startByte: int,
  endByte: int,
};

type finding = {
  ruleId: string,
  severity: string,
  message: string,
};

type t = {
  file: string,
  start: position,
  text: string,
  replacement: option(replacement),
  finding: option(finding),
};

let decode: Js.Json.t => option(t);

let decodeAll: array(Js.Json.t) => array(t);
