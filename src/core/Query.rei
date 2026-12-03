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

let decodeSearch: Js.Json.t => result(request, string);

let decodeRewrite: Js.Json.t => result(request, string);

let decodeTarget: Js.Json.t => result(target, string);

let decodeToken: Js.Json.t => result(string, string);
