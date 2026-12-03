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

let text: string => content;

let success: string => result;

let failure: string => result;
