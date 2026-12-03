let ( let* ) = (promise, next) => Js.Promise.then_(next, promise);

let respond = text => Js.Promise.resolve(PiTool.success(text));

let fail = text => Js.Promise.resolve(PiTool.failure(text));

let schema = Js.Json.parseExn;

let pathsProperty = {|"paths": {"type": "array", "items": {"type": "string"}, "description": "Files or directories inside the working directory. Default: the working directory."}|};

let jsonProperty = {|"json": {"type": "boolean", "description": "Return ast-grep's raw JSON instead of the compact output."}|};

let matcherProperties = {|"pattern": {"type": "string", "description": "ast-grep pattern: valid code with metavariables ($A one node, $$$ARGS several nodes, $_ anonymous)."},
  "rule": {"type": "string", "description": "Inline YAML rule (id, language, rule, optional fix) for relational matching (inside, has, not, all, any). Use instead of pattern."},
  "lang": {"type": "string", "description": "Language of the pattern (ts, tsx, js, python, rust, ...). Inferred from file extensions when omitted. Pattern only."}|};

let searchSchema =
  schema(
    "{\"type\": \"object\", \"properties\": {"
    ++ matcherProperties
    ++ ", "
    ++ pathsProperty
    ++ ", "
    ++ jsonProperty
    ++ "}, \"additionalProperties\": false}",
  );

let previewSchema =
  schema(
    "{\"type\": \"object\", \"properties\": {"
    ++ matcherProperties
    ++ {|, "rewrite": {"type": "string", "description": "Replacement for each match of pattern, may reuse its metavariables. Required with pattern."}, |}
    ++ pathsProperty
    ++ ", "
    ++ jsonProperty
    ++ "}, \"additionalProperties\": false}",
  );

let scanSchema =
  schema(
    "{\"type\": \"object\", \"properties\": {"
    ++ pathsProperty
    ++ ", "
    ++ jsonProperty
    ++ "}, \"additionalProperties\": false}",
  );

let applySchema =
  schema(
    {|{"type": "object", "properties": {"token": {"type": "string", "description": "Token returned by ast_grep_rewrite_preview."}}, "required": ["token"], "additionalProperties": false}|},
  );

let runAstGrep = (pi, workspace: Workspace.t, args) => {
  let config = Config.decode(Pi.settings(pi));
  let* output = Runner.run(~config, ~cwd=workspace.root, args);
  Js.Promise.resolve(
    switch (output) {
    | Ok({ stdout, stderr }) =>
      Ok((config, Outcome.interpret(~stdout, ~stderr)))
    | Error(failure) => Error(Runner.describe(failure))
    },
  );
};

let inWorkspace = (decoded, ~cwd, ~paths, next) =>
  switch (decoded) {
  | Error(message) => fail(message)
  | Ok(request) =>
    switch (Workspace.resolve(~cwd, paths(request))) {
    | Error(message) => fail(message)
    | Ok(workspace) => next(request, workspace)
    }
  };

let astGrep = (pi, workspace, args, next) => {
  let* outcome = runAstGrep(pi, workspace, args);
  switch (outcome) {
  | Error(message) => fail(message)
  | Ok((config, outcome)) => next(config, outcome)
  };
};

let search = (pi, params, context: PiTool.context) =>
  inWorkspace(
    Query.decodeSearch(params),
    ~cwd=context.cwd,
    ~paths=request => request.target.paths,
    (request: Query.request, workspace) =>
      astGrep(
        pi,
        workspace,
        Command.search(request.matcher, workspace.paths),
        (config, outcome) =>
        switch (outcome) {
        | Ok({ items, warning }) when request.target.json =>
          respond(
            Format.raw(~max=config.maxResults, ~token=None, ~warning, items),
          )
        | Ok({ items, warning }) =>
          respond(
            Format.search(
              ~max=config.maxResults,
              ~warning,
              Match.decodeAll(items),
            ),
          )
        | Error(failure) => fail(Format.failure(failure))
        }
      ),
  );

let scan = (pi, params, context: PiTool.context) =>
  inWorkspace(
    Query.decodeTarget(params),
    ~cwd=context.cwd,
    ~paths=(target: Query.target) => target.paths,
    (target, workspace) =>
      astGrep(
        pi, workspace, Command.scan(workspace.paths), (config, outcome) =>
        switch (outcome) {
        | Ok({ items, warning }) when target.json =>
          respond(
            Format.raw(~max=config.maxResults, ~token=None, ~warning, items),
          )
        | Ok({ items, warning }) =>
          respond(
            Format.scan(
              ~max=config.maxResults,
              ~warning,
              Match.decodeAll(items),
            ),
          )
        | Error(NoConfig) => respond(Format.noConfig)
        | Error(Failed(message)) => fail(message)
        }
      ),
  );

let previewFile = (workspace, file: Plan.file) => {
  let absolute = Workspace.absolute(workspace, file.path);
  switch (Node.readText(absolute)) {
  | Some(original) =>
    Ok(
      {
        path: file.path,
        absolute,
        original,
        updated: Plan.rewrite(~content=original, file),
        changes: List.length(file.changes),
      }: Previews.file,
    )
  | None => Error("cannot read " ++ file.path)
  };
};

let previewFiles = (workspace, plan: Plan.t) =>
  List.fold_right(
    (file, files) =>
      switch (files, previewFile(workspace, file)) {
      | (Ok(files), Ok(preview)) => Ok([preview, ...files])
      | (Error(message), _)
      | (Ok(_), Error(message)) => Error(message)
      },
    plan.files,
    Ok([]),
  );

let showPreview = (~config: Config.t, ~json, ~warning, ~items, token, plan) =>
  json
    ? Format.raw(
        ~max=config.maxResults,
        ~token=Some(token),
        ~warning,
        items,
      )
    : Format.preview(~max=config.maxResults, ~token, ~warning, plan);

let preview = (pi, params, context: PiTool.context) =>
  inWorkspace(
    Query.decodeRewrite(params),
    ~cwd=context.cwd,
    ~paths=request => request.target.paths,
    (request: Query.request, workspace) =>
      astGrep(
        pi,
        workspace,
        Command.search(request.matcher, workspace.paths),
        (config, outcome) =>
        switch (outcome) {
        | Ok({ items, warning }) =>
          let plan = Plan.build(Match.decodeAll(items));
          if (Plan.changeCount(plan) == 0) {
            respond(Format.noChanges(~warning, plan));
          } else {
            switch (previewFiles(workspace, plan)) {
            | Ok(files) =>
              respond(
                showPreview(
                  ~config,
                  ~json=request.target.json,
                  ~warning,
                  ~items,
                  Previews.add(files),
                  plan,
                ),
              )
            | Error(message) => fail(message)
            };
          };
        | Error(failure) => fail(Format.failure(failure))
        }
      ),
  );

type applied =
  | Written(string, int)
  | Skipped(string);

let applyFile = (file: Previews.file) =>
  Pi.withFileMutationQueue(file.absolute, () =>
    Js.Promise.resolve(
      Node.readText(file.absolute) == Some(file.original)
      && Node.writeText(file.absolute, file.updated)
        ? Written(file.path, file.changes) : Skipped(file.path),
    )
  );

let applyAll = files =>
  List.fold_left(
    (done_, file) => {
      let* results = done_;
      let* result = applyFile(file);
      Js.Promise.resolve([result, ...results]);
    },
    Js.Promise.resolve([]),
    files,
  )
  |> Js.Promise.then_(results => Js.Promise.resolve(List.rev(results)));

let summarize = results =>
  Format.applied(
    ~written=
      List.filter_map(
        result =>
          switch (result) {
          | Written(path, changes) => Some((path, changes))
          | Skipped(_) => None
          },
        results,
      ),
    ~skipped=
      List.filter_map(
        result =>
          switch (result) {
          | Written(_) => None
          | Skipped(path) => Some(path)
          },
        results,
      ),
  );

let apply = (_pi, params, _context: PiTool.context) =>
  switch (Query.decodeToken(params)) {
  | Error(message) => fail(message)
  | Ok(token) =>
    switch (Previews.take(token)) {
    | None => fail("unknown or already used token: " ++ token)
    | Some(files) =>
      let* results = applyAll(files);
      respond(summarize(results));
    }
  };

let guideline = "Use ast_grep_search for structural code search (calls, definitions, syntax shapes) instead of text search, ast_grep_rewrite_preview then ast_grep_apply for mass refactors, and ast_grep_scan to run the project's ast-grep lint rules.";

let definition =
    (
      ~name,
      ~label,
      ~description,
      ~snippet,
      ~guidelines=[||],
      ~parameters,
      run,
      pi,
    )
    : PiTool.definition => {
  name,
  label,
  description,
  promptSnippet: snippet,
  promptGuidelines: guidelines,
  parameters,
  execute: (_id, params, _signal, _update, context) =>
    run(pi, params, context),
};

let definitions = [
  definition(
    ~name="ast_grep_search",
    ~label="ast-grep search",
    ~description=
      "Search code by syntax tree with ast-grep. Give either a pattern (with optional lang) or an inline YAML rule. Paths must stay inside the working directory. Output: matches grouped by file as line:column and the matched code.",
    ~snippet="Structural code search with ast-grep patterns or YAML rules",
    ~guidelines=[|guideline|],
    ~parameters=searchSchema,
    search,
  ),
  definition(
    ~name="ast_grep_rewrite_preview",
    ~label="ast-grep rewrite preview",
    ~description=
      "Preview a structural rewrite without writing anything: pattern + rewrite, or an inline YAML rule with fix. Returns a single-use token and a compact diff; pass the token to ast_grep_apply to write exactly these changes.",
    ~snippet="Preview a mass refactor with ast-grep and get an apply token",
    ~parameters=previewSchema,
    preview,
  ),
  definition(
    ~name="ast_grep_apply",
    ~label="ast-grep apply",
    ~description=
      "Write the changes of a preview made by ast_grep_rewrite_preview. The token is single-use. Files modified since the preview are skipped and listed; the others are written.",
    ~snippet="Apply a previewed ast-grep rewrite by token",
    ~parameters=applySchema,
    apply,
  ),
  definition(
    ~name="ast_grep_scan",
    ~label="ast-grep scan",
    ~description=
      "Run the project's ast-grep lint rules (sgconfig.yml and its rule directories) on paths inside the working directory. Output: one line per finding as file:line:column, severity, rule id and message.",
    ~snippet="Lint the project with its ast-grep rules",
    ~parameters=scanSchema,
    scan,
  ),
];

let register = pi =>
  List.iter(definition => Pi.registerTool(pi, definition(pi)), definitions);
