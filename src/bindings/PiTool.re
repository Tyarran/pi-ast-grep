type content;

type signal;

type update;

type context = {cwd: string};

type result = {
  content: array(content),
  isError: bool,
};

type definition = {
  name: string,
  label: string,
  description: string,
  promptSnippet: string,
  promptGuidelines: array(string),
  parameters: Js.Json.t,
  execute:
    (string, Js.Json.t, signal, update, context) => Js.Promise.t(result),
};

type textContent = {
  [@mel.as "type"]
  kind: string,
  text: string,
};

external fromText: textContent => content = "%identity";

let text = text =>
  fromText({
    kind: "text",
    text,
  });

let success = message => {
  content: [|text(message)|],
  isError: false,
};

let failure = message => {
  content: [|text(message)|],
  isError: true,
};
