type failure =
  | NotFound(string)
  | TimedOut(int)
  | Crashed(string);

type output = {
  stdout: string,
  stderr: string,
};

let collect = (stream, chunks) => {
  Node.setEncoding(stream, "utf8");
  Node.onData(stream, chunk => chunks := [chunk, ...chunks^]);
};

let joined = chunks => String.concat("", List.rev(chunks^));

let start = (~config: Config.t, ~cwd, args, finish) => {
  let child =
    Node.spawn(
      config.binary,
      args,
      {
        cwd,
        stdio: [|"ignore", "pipe", "pipe"|],
      },
    );
  let stdout = ref([]);
  let stderr = ref([]);
  collect(Node.stdout(child), stdout);
  collect(Node.stderr(child), stderr);
  let timer =
    Node.setTimeout(
      () => {
        Node.kill(child, "SIGKILL");
        finish(Error(TimedOut(config.timeoutSeconds)));
      },
      config.timeoutSeconds * 1000,
    );
  Node.onError(
    child,
    error => {
      Node.clearTimeout(timer);
      finish(
        Error(
          switch (Node.errorCode(error)) {
          | Some("ENOENT") => NotFound(config.binary)
          | Some(_)
          | None =>
            Crashed(Js.Exn.message(error) |> Option.value(~default="error"))
          },
        ),
      );
    },
  );
  Node.onClose(
    child,
    _code => {
      Node.clearTimeout(timer);
      finish(
        Ok({
          stdout: joined(stdout),
          stderr: joined(stderr),
        }),
      );
    },
  );
};

let run = (~config, ~cwd, args) =>
  Js.Promise.make((~resolve, ~reject as _) => {
    let settled = ref(false);
    let finish = value =>
      if (! settled^) {
        settled := true;
        resolve(. value);
      };
    try(start(~config, ~cwd, args, finish)) {
    | _ => finish(Error(Crashed("could not start " ++ config.binary)))
    };
  });

let describe = failure =>
  switch (failure) {
  | NotFound(binary) => "ast-grep not found (" ++ binary ++ ")"
  | TimedOut(seconds) =>
    "ast-grep timed out after " ++ string_of_int(seconds) ++ "s"
  | Crashed(message) => "ast-grep failed: " ++ message
  };
