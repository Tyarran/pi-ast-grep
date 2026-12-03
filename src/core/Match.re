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

let ( let* ) = Option.bind;

let decodePosition = json => {
  let* line = Json.int(json, "line");
  let* column = Json.int(json, "column");
  Some({
    line,
    column,
  });
};

let decodeReplacement = json => {
  let* text = Json.string(json, "replacement");
  let* offsets = Json.field(json, "replacementOffsets");
  let* startByte = Json.int(offsets, "start");
  let* endByte = Json.int(offsets, "end");
  Some({
    text,
    startByte,
    endByte,
  });
};

let decodeFinding = json => {
  let* ruleId = Json.string(json, "ruleId");
  Some({
    ruleId,
    severity: Json.string(json, "severity") |> Option.value(~default="hint"),
    message: Json.string(json, "message") |> Option.value(~default=""),
  });
};

let decode = json => {
  let* file = Json.string(json, "file");
  let* text = Json.string(json, "text");
  let* range = Json.field(json, "range");
  let* start = Json.field(range, "start") |> Option.bind(_, decodePosition);
  Some({
    file,
    start,
    text,
    replacement: decodeReplacement(json),
    finding: decodeFinding(json),
  });
};

let byLocation = (left, right) =>
  compare(
    (left.file, left.start.line, left.start.column),
    (right.file, right.start.line, right.start.column),
  );

let decodeAll = items =>
  items
  |> Array.to_list
  |> List.filter_map(decode)
  |> List.stable_sort(byLocation)
  |> Array.of_list;
