let lines = text => String.split_on_char('\n', text);

let firstLine = text =>
  switch (lines(text)) {
  | [first, _, ..._] => first ++ {js| …|js}
  | [first] => first
  | [] => text
  };

let location = (item: Match.t) =>
  string_of_int(item.start.line + 1)
  ++ ":"
  ++ string_of_int(item.start.column + 1);

let pad = (width, text) =>
  text ++ String.make(max(0, width - String.length(text)), ' ');

let take = (count, items) =>
  Array.sub(items, 0, min(count, Array.length(items)));

let distinctFiles = items =>
  List.fold_left(
    (files, item: Match.t) =>
      List.mem(item.file, files) ? files : files @ [item.file],
    [],
    Array.to_list(items),
  );

let plural = (count, singular) => {
  let suffix = Js.String.endsWith(~suffix="ch", singular) ? "es" : "s";
  string_of_int(count) ++ " " ++ singular ++ (count == 1 ? "" : suffix);
};

let notShown = hidden =>
  hidden > 0 ? ["+" ++ string_of_int(hidden) ++ " not shown"] : [];

let withWarning = (warning, body) =>
  switch (warning) {
  | Some(text) => body @ ["", text]
  | None => body
  };

let render = parts => String.concat("\n", parts);

let summary = (items, noun) =>
  plural(Array.length(items), noun)
  ++ " / "
  ++ plural(List.length(distinctFiles(items)), "file");

let search = (~max, ~warning, items) =>
  if (Array.length(items) == 0) {
    render(withWarning(warning, ["no matches"]));
  } else {
    let shown = take(max, items);
    let width =
      Array.fold_left(
        (width, item) => Stdlib.max(width, String.length(location(item))),
        0,
        shown,
      );
    let grouped =
      distinctFiles(shown)
      |> List.concat_map(file =>
           [
             file,
             ...shown
                |> Array.to_list
                |> List.filter((item: Match.t) => item.file == file)
                |> List.map(item =>
                     "  "
                     ++ pad(width, location(item))
                     ++ "  "
                     ++ firstLine(item.text)
                   ),
           ]
         );
    render(
      withWarning(
        warning,
        grouped
        @ [summary(items, "match")]
        @ notShown(Array.length(items) - Array.length(shown)),
      ),
    );
  };

let findingLine = (item: Match.t) => {
  let (severity, ruleId, message) =
    switch (item.finding) {
    | Some(finding) => (finding.severity, finding.ruleId, finding.message)
    | None => ("hint", "-", "")
    };
  String.concat(
    "  ",
    List.filter(
      part => part != "",
      [item.file ++ ":" ++ location(item), severity, ruleId, message],
    ),
  );
};

let scan = (~max, ~warning, items) =>
  if (Array.length(items) == 0) {
    render(withWarning(warning, ["no findings"]));
  } else {
    let shown = take(max, items);
    render(
      withWarning(
        warning,
        (shown |> Array.to_list |> List.map(findingLine))
        @ [summary(items, "finding")]
        @ notShown(Array.length(items) - Array.length(shown)),
      ),
    );
  };

let optionalField = (name, encode, value) =>
  switch (value) {
  | Some(value) => [(name, encode(value))]
  | None => []
  };

let raw = (~max, ~token, ~warning, items) => {
  let shown = take(max, items);
  let hidden = Array.length(items) - Array.length(shown);
  Js.Json.stringify(
    Json.object_(
      optionalField("token", Js.Json.string, token)
      @ [("items", Js.Json.array(shown))]
      @ optionalField(
          "notShown",
          count => Js.Json.number(float_of_int(count)),
          hidden > 0 ? Some(hidden) : None,
        )
      @ optionalField("warning", Js.Json.string, warning),
    ),
  );
};

let block = (~label, ~indent, text) =>
  lines(text)
  |> List.mapi((index, line) =>
       (index == 0 ? label : String.make(String.length(label), ' ')) ++ line
     )
  |> List.map(line => indent ++ line);

let changeLines = (change: Plan.change) => {
  let label = string_of_int(change.line + 1) ++ ": ";
  let gap = String.make(String.length(label), ' ');
  block(~label=label ++ "- ", ~indent="  ", change.before)
  @ block(~label=gap ++ "+ ", ~indent="  ", change.after);
};

let overlappingNote = (plan: Plan.t) =>
  plan.overlapping > 0
    ? [
      plural(plan.overlapping, "overlapping match")
      ++ " skipped: preview again after apply",
    ]
    : [];

let preview = (~max, ~token, ~warning, plan: Plan.t) => {
  let total = Plan.changeCount(plan);
  let (body, shown) =
    List.fold_left(
      ((body, shown), file: Plan.file) => {
        let visible =
          List.filteri((index, _) => shown + index < max, file.changes);
        visible == []
          ? (body, shown)
          : (
            body @ [file.path, ...List.concat_map(changeLines, visible)],
            shown + List.length(visible),
          );
      },
      ([], 0),
      plan.files,
    );
  render(
    withWarning(
      warning,
      [
        "token: "
        ++ token
        ++ "  ("
        ++ plural(total, "change")
        ++ " / "
        ++ plural(List.length(plan.files), "file")
        ++ ")",
        ...body,
      ]
      @ notShown(total - shown)
      @ overlappingNote(plan),
    ),
  );
};

let noChanges = (~warning, plan: Plan.t) =>
  render(withWarning(warning, ["no changes"] @ overlappingNote(plan)));

let applied = (~written, ~skipped) => {
  let changes =
    List.fold_left((sum, (_, count)) => sum + count, 0, written);
  let writtenLine =
    written == []
      ? {js|⚠️ nothing written|js}
      : {js|✅ |js}
        ++ plural(changes, "change")
        ++ " / "
        ++ plural(List.length(written), "file")
        ++ " written";
  let skippedLine =
    skipped == []
      ? []
      : [
        {js|⚠️ skipped (modified since preview): |js}
        ++ String.concat(", ", skipped),
      ];
  render([writtenLine, ...skippedLine]);
};

let noConfig = "no ast-grep configuration found (sgconfig.yml) in the working directory or its parents";

let failure = (failure: Outcome.failure) =>
  switch (failure) {
  | NoConfig => noConfig
  | Failed(message) => message
  };
