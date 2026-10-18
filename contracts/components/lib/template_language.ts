/**
 * Lexical parts of the registry template language: `{{placeholder}}` scanning and the decode-time
 * condition grammar used by `if:` and `when:`. Evaluation belongs to the cores; this module only
 * checks syntax and reports which placeholders a template string uses and how.
 */

/** One `{{path|filter}}` occurrence. */
export interface PlaceholderRef {
 readonly raw: string;
 readonly path: readonly string[];
 /** `{{= expr}}` decode-time arithmetic (components-v0.1 section 10.7); `path` is empty. */
 readonly expr?: string;
 readonly filter?: string;
 readonly start: number;
 readonly end: number;
}

export interface PlaceholderScan {readonly refs: readonly PlaceholderRef[]; readonly errors: readonly string[]; readonly whole: boolean}

const PLACEHOLDER_PATTERN = /\{\{([^{}]*)\}\}/gu;
const PLACEHOLDER_BODY = /^([a-z][a-z0-9_]*(?:\.[a-z0-9_]+)*)(?:\|([a-z]+))?$/u;
/** Filters understood by the template language. */
export const PLACEHOLDER_FILTERS: readonly string[] = Object.freeze(["auto"]);

/** Finds every placeholder in `text`, reporting malformed or stray braces. `whole` = the text is exactly one placeholder. */
export function scan_placeholders(text: string): PlaceholderScan {
 const refs: PlaceholderRef[] = [];
 const errors: string[] = [];
 for (const match of text.matchAll(PLACEHOLDER_PATTERN)) {
  const body = (match[1] ?? "").trim();
  if (body.startsWith("=")) {
   const expr = body.slice(1).trim();
   const start = match.index ?? 0;
   if (expr === "" || expr.length > 256) errors.push(`malformed arithmetic placeholder "${match[0]}" (expected {{= expression}}, at most 256 characters)`);
   else refs.push({raw: match[0], path: [], expr, start, end: start + match[0].length});
   continue;
  }
  const parsed = PLACEHOLDER_BODY.exec(body);
  if (!parsed) { errors.push(`malformed placeholder "${match[0]}" (expected {{name}}, {{a.b}} or {{name|auto}})`); continue; }
  const filter = parsed[2];
  if (filter !== undefined && !PLACEHOLDER_FILTERS.includes(filter)) { errors.push(`unknown placeholder filter "${filter}" in "${match[0]}"`); continue; }
  const start = match.index ?? 0;
  refs.push({raw: match[0], path: (parsed[1] ?? "").split("."), ...(filter === undefined ? {} : {filter}), start, end: start + match[0].length});
 }
 const stripped = text.replace(PLACEHOLDER_PATTERN, "");
 if (stripped.includes("{{") || stripped.includes("}}")) errors.push(`unbalanced "{{" or "}}" in "${text.length > 60 ? `${text.slice(0, 57)}...` : text}"`);
 const whole = refs.length === 1 && refs[0]?.start === 0 && refs[0].end === text.length;
 return {refs, errors, whole};
}

/** How a placeholder is used inside a condition. `presence` = only compared with `unset`; `value` = its value is read. */
export interface ConditionUse {readonly ref: PlaceholderRef; readonly mode: "presence" | "value"}
export interface ConditionParse {readonly uses: readonly ConditionUse[]; readonly errors: readonly string[]}

type Token =
 | {readonly type: "ref"; readonly ref: PlaceholderRef}
 | {readonly type: "literal"; readonly text: string}
 | {readonly type: "unset"}
 | {readonly type: "op"; readonly text: string};

function tokenize(text: string, errors: string[]): Token[] {
 const tokens: Token[] = [];
 let index = 0;
 while (index < text.length) {
  const rest = text.slice(index);
  const space = /^\s+/u.exec(rest);
  if (space) { index += space[0].length; continue; }
  const placeholder = /^\{\{[^{}]*\}\}/u.exec(rest);
  if (placeholder) {
   const scan = scan_placeholders(placeholder[0]);
   errors.push(...scan.errors);
   const ref = scan.refs[0];
   if (ref) tokens.push({type: "ref", ref: {...ref, start: index, end: index + placeholder[0].length}});
   index += placeholder[0].length;
   continue;
  }
  const quoted = /^'(?:[^'\\]|\\.)*'|^"(?:[^"\\]|\\.)*"/u.exec(rest);
  if (quoted) { tokens.push({type: "literal", text: quoted[0]}); index += quoted[0].length; continue; }
  const number = /^-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?/u.exec(rest);
  if (number) { tokens.push({type: "literal", text: number[0]}); index += number[0].length; continue; }
  const word = /^[a-z]+/u.exec(rest);
  if (word) {
   if (word[0] === "true" || word[0] === "false") tokens.push({type: "literal", text: word[0]});
   else if (word[0] === "unset") tokens.push({type: "unset"});
   else errors.push(`unknown word "${word[0]}" in condition (allowed: true, false, unset)`);
   index += word[0].length;
   continue;
  }
  const operator = /^(?:==|!=|<=|>=|&&|\|\||<|>|!|\(|\))/u.exec(rest);
  if (operator) { tokens.push({type: "op", text: operator[0]}); index += operator[0].length; continue; }
  errors.push(`unexpected character "${rest[0] ?? ""}" in condition`);
  index++;
 }
 return tokens;
}

/**
 * Parses a decode-time condition:
 * `or := and ('||' and)*`, `and := compare ('&&' compare)*`, `compare := unary (('=='|'!='|'<'|'<='|'>'|'>=') unary)?`,
 * `unary := '!' unary | '(' or ')' | placeholder | literal | unset`.
 */
export function parse_condition(text: string): ConditionParse {
 const errors: string[] = [];
 const tokens = tokenize(text, errors);
 const uses: ConditionUse[] = [];
 let position = 0;
 const peek = (): Token | undefined => tokens[position];
 const take_op = (op: string): boolean => { const token = peek(); if (token?.type === "op" && token.text === op) { position++; return true; } return false; };

 interface Operand {readonly ref?: PlaceholderRef; readonly is_unset: boolean}
 function unary(): Operand | undefined {
  const token = peek();
  if (!token) { errors.push("condition ends unexpectedly"); return undefined; }
  if (token.type === "op" && token.text === "!") { position++; const inner = unary(); if (inner?.ref) uses.push({ref: inner.ref, mode: "value"}); return {is_unset: false}; }
  if (token.type === "op" && token.text === "(") {
   position++; or_expression();
   if (!take_op(")")) errors.push("missing closing parenthesis in condition");
   return {is_unset: false};
  }
  if (token.type === "ref") { position++; return {ref: token.ref, is_unset: false}; }
  if (token.type === "unset") { position++; return {is_unset: true}; }
  if (token.type === "literal") { position++; return {is_unset: false}; }
  errors.push(`unexpected "${token.text}" in condition`);
  position++;
  return undefined;
 }
 function compare(): Operand | undefined {
  const left = unary();
  const token = peek();
  if (token?.type === "op" && ["==", "!=", "<", "<=", ">", ">="].includes(token.text)) {
   position++;
   const right = unary();
   const presence = (token.text === "==" || token.text === "!=") && ((left?.is_unset ?? false) || (right?.is_unset ?? false));
   for (const operand of [left, right]) if (operand?.ref) uses.push({ref: operand.ref, mode: presence ? "presence" : "value"});
   return {is_unset: false};
  }
  if (left?.ref) uses.push({ref: left.ref, mode: "value"});
  return left ? {is_unset: false} : undefined;
 }
 function and_expression(): void { compare(); while (take_op("&&")) compare(); }
 function or_expression(): void { and_expression(); while (take_op("||")) and_expression(); }
 if (tokens.length === 0) errors.push("empty condition");
 else {
  or_expression();
  if (position < tokens.length) errors.push(`unexpected trailing "${(tokens[position] as {text?: string}).text ?? "token"}" in condition`);
 }
 return {uses, errors};
}

/** Cheap structural check of an `=` expression: balanced parentheses/brackets and closed quotes after placeholders are blanked. */
export function check_expression_shape(text: string): string[] {
 const errors: string[] = [];
 const blanked = text.replace(PLACEHOLDER_PATTERN, "0");
 let quote = "";
 const stack: string[] = [];
 const pairs: Readonly<Record<string, string>> = {")": "(", "]": "["};
 for (const char of blanked) {
  if (quote) { if (char === quote) quote = ""; continue; }
  if (char === "'" || char === '"') { quote = char; continue; }
  if (char === "(" || char === "[") stack.push(char);
  else if (char === ")" || char === "]") { if (stack.pop() !== pairs[char]) { errors.push("unbalanced brackets in expression"); return errors; } }
 }
 if (quote) errors.push("unclosed quote in expression");
 if (stack.length > 0) errors.push("unclosed bracket in expression");
 return errors;
}

/** Names read by a `{{= expr}}` body (identifiers that are not literals, keywords or function names). */
export function expression_names(expr: string): readonly string[] {
 const names: string[] = [];
 const stripped = expr.replace(/'(?:[^'\\]|\\.)*'|"(?:[^"\\]|\\.)*"/gu, "''");
 for (const match of stripped.matchAll(/[a-z_][a-z0-9_]*(?:\.[a-z0-9_]+)*/gu)) {
  const name = match[0];
  const after = stripped.slice((match.index ?? 0) + name.length).trimStart();
  if (after.startsWith("(") || ["true", "false", "unset"].includes(name)) continue;
  names.push(name);
 }
 return names;
}
/** Functions a `{{= expr}}` may call. */
export const EXPRESSION_FUNCTIONS: readonly string[] = Object.freeze(["min", "max", "abs", "floor", "ceil", "round", "clamp", "len", "if"]);
/** Function names called by a `{{= expr}}` body. */
export function expression_calls(expr: string): readonly string[] {
 const stripped = expr.replace(/'(?:[^'\\]|\\.)*'|"(?:[^"\\]|\\.)*"/gu, "''");
 return [...stripped.matchAll(/([a-z_][a-z0-9_]*)\s*\(/gu)].map(match => match[1] ?? "");
}
