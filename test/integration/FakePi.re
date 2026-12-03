type t;

external api: t => Pi.api = "%identity";

let binary: string = [%mel.raw
  {|require("node:path").resolve(process.cwd(), "node_modules/.bin/ast-grep")|}
];

let create: (~binary: string, ~cwd: string) => t = [%mel.raw
  {|function (binary, cwd) {
    return {
      cwd,
      handlers: {},
      tools: new Map(),
      on(name, handler) { this.handlers[name] = handler; },
      registerTool(definition) { this.tools.set(definition.name, definition); },
      getSettings() { return { astGrep: { binary, maxResults: 50, timeoutSeconds: 10 } }; },
    };
  }|}
];

let emit: (t, string) => unit = [%mel.raw
  {|function (fake, name) { fake.handlers[name]({}, { cwd: fake.cwd }); }|}
];

let toolNames: t => array(string) = [%mel.raw
  {|function (fake) { return [...fake.tools.keys()].sort(); }|}
];

let guidelines: (t, string) => array(string) = [%mel.raw
  {|function (fake, name) { return fake.tools.get(name).promptGuidelines; }|}
];

type result = {
  text: string,
  isError: bool,
};

let execute: (t, string, Js.Json.t) => Js.Promise.t(result) = [%mel.raw
  {|function (fake, name, params) {
    return fake.tools
      .get(name)
      .execute("call", params, undefined, undefined, { cwd: fake.cwd })
      .then((result) => ({
        text: result.content.map((item) => item.text).join("\n"),
        isError: result.isError,
      }));
  }|}
];

let project: array((string, string)) => string = [%mel.raw
  {|function (files) {
    const fs = require("node:fs");
    const path = require("node:path");
    const root = fs.realpathSync(fs.mkdtempSync(path.join(require("node:os").tmpdir(), "pi-ast-grep-")));
    for (const [name, content] of files) {
      const target = path.join(root, name);
      fs.mkdirSync(path.dirname(target), { recursive: true });
      fs.writeFileSync(target, content);
    }
    return root;
  }|}
];

let read: (string, string) => string = [%mel.raw
  {|function (root, name) { return require("node:fs").readFileSync(require("node:path").join(root, name), "utf8"); }|}
];

let write: (string, string, string) => unit = [%mel.raw
  {|function (root, name, content) { require("node:fs").writeFileSync(require("node:path").join(root, name), content); }|}
];
