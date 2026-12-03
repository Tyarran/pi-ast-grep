let unitBytes = code =>
  if (code < 0x80) {
    (1, 1);
  } else if (code < 0x800) {
    (2, 1);
  } else if (code >= 0xD800 && code <= 0xDBFF) {
    (4, 2);
  } else {
    (3, 1);
  };

let codeAt = (text, index) =>
  int_of_float(Js.String.charCodeAt(~index, text));

let indicesOfBytes = (text, offsets) => {
  let length = Js.String.length(text);
  let rec walk = (index, bytes, offsets, found) =>
    switch (offsets) {
    | [] => List.rev(found)
    | [offset, ...rest] when bytes >= offset || index >= length =>
      walk(index, bytes, rest, [index, ...found])
    | [_, ..._] =>
      let (size, units) = unitBytes(codeAt(text, index));
      walk(index + units, bytes + size, offsets, found);
    };
  walk(0, 0, offsets, []);
};
