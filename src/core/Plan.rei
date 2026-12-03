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

let build: array(Match.t) => t;

let changeCount: t => int;

let rewrite: (~content: string, file) => string;
