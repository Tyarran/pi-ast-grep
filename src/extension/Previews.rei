type file = {
  path: string,
  absolute: string,
  original: string,
  updated: string,
  changes: int,
};

let add: list(file) => string;

let take: string => option(list(file));

let clear: unit => unit;
