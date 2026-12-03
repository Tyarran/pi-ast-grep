let json = Js.Json.parseExn;

let settings = text =>
  switch (Js.Json.decodeObject(json(text))) {
  | Some(fields) => fields
  | None => failwith("expected a JSON object")
  };

let items = text =>
  switch (Js.Json.decodeArray(json(text))) {
  | Some(items) => items
  | None => failwith("expected a JSON array")
  };

let matches = text => Match.decodeAll(items(text));

let item =
    (~file="a.ts", ~line=0, ~column=0, ~text="x", ~replacement=?, ~rule=?, ()) => {
  let base = [
    ("file", Js.Json.string(file)),
    ("text", Js.Json.string(text)),
    (
      "range",
      Json.object_([
        (
          "start",
          Json.object_([
            ("line", Js.Json.number(float_of_int(line))),
            ("column", Js.Json.number(float_of_int(column))),
          ]),
        ),
      ]),
    ),
  ];
  let withReplacement =
    switch (replacement) {
    | Some((replacementText, start, end_)) => [
        ("replacement", Js.Json.string(replacementText)),
        (
          "replacementOffsets",
          Json.object_([
            ("start", Js.Json.number(float_of_int(start))),
            ("end", Js.Json.number(float_of_int(end_))),
          ]),
        ),
      ]
    | None => []
    };
  let withRule =
    switch (rule) {
    | Some((ruleId, severity, message)) => [
        ("ruleId", Js.Json.string(ruleId)),
        ("severity", Js.Json.string(severity)),
        ("message", Js.Json.string(message)),
      ]
    | None => []
    };
  Json.object_(base @ withReplacement @ withRule);
};

let decoded = items => Match.decodeAll(Array.of_list(items));

let lines = parts => String.concat("\n", parts);
