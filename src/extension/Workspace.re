type t = {
  root: string,
  paths: list(string),
};

let canonical = path => Node.realpath(path) |> Option.value(~default=path);

let confine = (~root, requested) =>
  switch (
    Paths.within(
      ~root,
      canonical(Node.resolvePath(root, Paths.normalizeArgument(requested))),
    )
  ) {
  | Some(relative) => Ok(relative)
  | None => Error("path outside the working directory: " ++ requested)
  };

let resolve = (~cwd, requested) => {
  let root = canonical(cwd);
  List.fold_right(
    (path, paths) =>
      switch (paths, confine(~root, path)) {
      | (Ok(paths), Ok(relative)) => Ok([relative, ...paths])
      | (Error(message), _)
      | (Ok(_), Error(message)) => Error(message)
      },
    requested,
    Ok([]),
  )
  |> Result.map(paths =>
       {
         root,
         paths,
       }
     );
};

let absolute = (workspace, path) => Node.resolvePath(workspace.root, path);
