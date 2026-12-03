let normalizeArgument = path =>
  String.length(path) > 0 && path.[0] == '@'
    ? String.sub(path, 1, String.length(path) - 1) : path;

let within = (~root, path) =>
  if (path == root) {
    Some(".");
  } else {
    let prefix = root == "/" ? "/" : root ++ "/";
    let prefixLength = String.length(prefix);
    let pathLength = String.length(path);
    pathLength > prefixLength && String.sub(path, 0, prefixLength) == prefix
      ? Some(String.sub(path, prefixLength, pathLength - prefixLength))
      : None;
  };
