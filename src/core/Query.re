type pattern = {
  pattern: string,
  lang: option(string),
  rewrite: option(string),
};

type matcher =
  | Pattern(pattern)
  | Rule(string);

type target = {
  paths: list(string),
  json: bool,
};

type request = {
  matcher,
  target,
};

let ( let* ) = Result.bind;

let optionalString = (params, name) =>
  switch (Json.field(params, name)) {
  | None => Ok(None)
  | Some(value) =>
    switch (Js.Json.decodeString(value)) {
    | Some(text) when String.trim(text) != "" => Ok(Some(text))
    | Some(_)
    | None => Error(name ++ " must be a non-empty string")
    }
  };

let decodePaths = params =>
  switch (Json.field(params, "paths")) {
  | None => Ok(["."])
  | Some(value) =>
    switch (Js.Json.decodeString(value), Js.Json.decodeArray(value)) {
    | (Some(path), _) => Ok([path])
    | (None, Some([||])) => Ok(["."])
    | (None, Some(items)) =>
      let paths = items |> Array.to_list |> List.map(Js.Json.decodeString);
      List.for_all(Option.is_some, paths)
        ? Ok(List.filter_map(Fun.id, paths))
        : Error("paths must be an array of strings");
    | (None, None) => Error("paths must be an array of strings")
    }
  };

let decodeJson = params =>
  switch (Json.field(params, "json")) {
  | None => Ok(false)
  | Some(value) =>
    switch (Js.Json.decodeBoolean(value)) {
    | Some(flag) => Ok(flag)
    | None => Error("json must be a boolean")
    }
  };

let decodeTarget = params => {
  let* paths = decodePaths(params);
  let* json = decodeJson(params);
  Ok({
    paths,
    json,
  });
};

let decodeMatcher = (~rewriteRequired, params) => {
  let* pattern = optionalString(params, "pattern");
  let* rule = optionalString(params, "rule");
  let* lang = optionalString(params, "lang");
  let* rewrite = optionalString(params, "rewrite");
  switch (pattern, rule, rewrite) {
  | (Some(_), Some(_), _) => Error("give either pattern or rule, not both")
  | (None, None, _) => Error("pattern or rule is required")
  | (Some(_), None, None) when rewriteRequired =>
    Error("rewrite is required with pattern")
  | (Some(_), None, Some(_)) when !rewriteRequired =>
    Error("rewrite is only accepted by ast_grep_rewrite_preview")
  | (Some(pattern), None, rewrite) =>
    Ok(
      Pattern({
        pattern,
        lang,
        rewrite,
      }),
    )
  | (None, Some(_), Some(_)) =>
    Error("rewrite only applies to pattern; put fix in the rule")
  | (None, Some(_), None) when Option.is_some(lang) =>
    Error("lang only applies to pattern; put language in the rule")
  | (None, Some(rule), None) => Ok(Rule(rule))
  };
};

let decodeRequest = (~rewriteRequired, params) => {
  let* matcher = decodeMatcher(~rewriteRequired, params);
  let* target = decodeTarget(params);
  Ok({
    matcher,
    target,
  });
};

let decodeSearch = decodeRequest(~rewriteRequired=false);

let decodeRewrite = decodeRequest(~rewriteRequired=true);

let decodeToken = params =>
  switch (optionalString(params, "token")) {
  | Ok(Some(token)) => Ok(token)
  | Ok(None) => Error("token is required")
  | Error(message) => Error(message)
  };
