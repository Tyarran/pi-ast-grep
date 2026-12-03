type change = {
  line: int,
  before: string,
  after: string,
  startByte: int,
  endByte: int,
};

type file = {
  path: string,
  changes: list(change),
};

type t = {
  files: list(file),
  overlapping: int,
};

let toChange = (item: Match.t) =>
  switch (item.replacement) {
  | Some(replacement) when replacement.text != item.text =>
    Some((
      item.file,
      {
        line: item.start.line,
        before: item.text,
        after: replacement.text,
        startByte: replacement.startByte,
        endByte: replacement.endByte,
      },
    ))
  | Some(_)
  | None => None
  };

let byPosition = (left, right) =>
  switch (compare(left.startByte, right.startByte)) {
  | 0 => compare(right.endByte, left.endByte)
  | order => order
  };

let withoutOverlaps = changes => {
  let rec keep = (lastEnd, changes, kept, dropped) =>
    switch (changes) {
    | [] => (List.rev(kept), dropped)
    | [change, ...rest] when change.startByte >= lastEnd =>
      keep(change.endByte, rest, [change, ...kept], dropped)
    | [_, ...rest] => keep(lastEnd, rest, kept, dropped + 1)
    };
  keep(0, List.sort(byPosition, changes), [], 0);
};

let filesInOrder = pairs =>
  List.fold_left(
    (paths, (path, _)) => List.mem(path, paths) ? paths : paths @ [path],
    [],
    pairs,
  );

let build = matches => {
  let pairs = matches |> Array.to_list |> List.filter_map(toChange);
  List.fold_left(
    (plan, path) => {
      let (changes, dropped) =
        pairs
        |> List.filter(((file, _)) => file == path)
        |> List.map(snd)
        |> withoutOverlaps;
      {
        files:
          plan.files
          @ [
            {
              path,
              changes,
            },
          ],
        overlapping: plan.overlapping + dropped,
      };
    },
    {
      files: [],
      overlapping: 0,
    },
    filesInOrder(pairs),
  );
};

let changeCount = plan =>
  List.fold_left(
    (count, file) => count + List.length(file.changes),
    0,
    plan.files,
  );

let rewrite = (~content, file) => {
  let offsets =
    List.concat_map(
      change => [change.startByte, change.endByte],
      file.changes,
    );
  let indices = Array.of_list(Utf8.indicesOfBytes(content, offsets));
  let (rewritten, last) =
    List.fold_left(
      ((parts, position), (index, change)) =>
        (
          [
            change.after,
            Js.String.slice(
              ~start=position,
              ~end_=indices[2 * index],
              content,
            ),
            ...parts,
          ],
          indices[2 * index + 1],
        ),
      ([], 0),
      List.mapi((index, change) => (index, change), file.changes),
    );
  String.concat(
    "",
    List.rev([Js.String.slice(~start=last, content), ...rewritten]),
  );
};
