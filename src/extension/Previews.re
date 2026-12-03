type file = {
  path: string,
  absolute: string,
  original: string,
  updated: string,
  changes: int,
};

let store: Hashtbl.t(string, list(file)) = Hashtbl.create(8);

let rec freshToken = () => {
  let token = "rw_" ++ Node.randomToken();
  Hashtbl.mem(store, token) ? freshToken() : token;
};

let add = files => {
  let token = freshToken();
  Hashtbl.replace(store, token, files);
  token;
};

let take = token => {
  let files = Hashtbl.find_opt(store, token);
  Hashtbl.remove(store, token);
  files;
};

let clear = () => Hashtbl.reset(store);
