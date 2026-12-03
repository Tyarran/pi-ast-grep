type t = {
  binary: string,
  maxResults: int,
  timeoutSeconds: int,
};

let key = "astGrep";

let default = {
  binary: "ast-grep",
  maxResults: 100,
  timeoutSeconds: 30,
};

let positiveInt = json =>
  switch (Js.Json.decodeNumber(json)) {
  | Some(number) when number >= 1. && Float.is_integer(number) =>
    Some(int_of_float(number))
  | Some(_)
  | None => None
  };

let nonBlankString = json =>
  switch (Js.Json.decodeString(json)) {
  | Some(text) when String.trim(text) != "" => Some(text)
  | Some(_)
  | None => None
  };

let decode = settings => {
  let fields =
    Js.Dict.get(settings, key) |> Option.bind(_, Js.Json.decodeObject);
  let read = (name, decoder, fallback) =>
    fields
    |> Option.bind(_, Js.Dict.get(_, name))
    |> Option.bind(_, decoder)
    |> Option.value(~default=fallback);
  {
    binary: read("binary", nonBlankString, default.binary),
    maxResults: read("maxResults", positiveInt, default.maxResults),
    timeoutSeconds:
      read("timeoutSeconds", positiveInt, default.timeoutSeconds),
  };
};
