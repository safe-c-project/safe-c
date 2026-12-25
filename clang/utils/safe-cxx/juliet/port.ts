// Source-to-source porter: rewrites a Juliet C++ case into Safe C++ spellings, bad and good code by the same rules.
//
// Juliet's formatting is regular (one statement per line), so this works line
// by line with a small symbol table per function. The rules:
//   owner:  a T* that the case deletes or frees  -> std::unique_ptr<T> or std::vector<T>;
//           delete/free -> juliet::release(std::move(p)), so a second delete is a second release
//   view:   a T* into a buffer nobody frees      -> std::span<T>, buffer - 8 -> subspan(-8)
//   ptr:    a T* to one local                    -> stays a raw pointer
//   arrays: T a[N], alloca                       -> std::array<T, N>
//   mem*/str*/wcs* calls                         -> index loops over the containers (juliet_port.hpp)
// A case whose bug has no spelling left after that is skipped, with the reason.
import { readFileSync } from "fs";
import { basename } from "path";

export type Src = { name: string; text: string };
export type Ported = { files: Src[] } | { skip: string };

const T = String.raw`(?:char|wchar_t|int64_t|int|long|short|double|twoIntsStruct|TwoIntsClass|FILE)`;

function stripComments(s: string) {
  return s.replace(/"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'|\/\*[\s\S]*?\*\/|\/\/[^\n]*/g, m => (m[0] === "/" ? "" : m));
}

// Reasons a case is not ported. The first match wins; tested on the whole case.
const SKIP: [RegExp, string][] = [
  [/\bw32|windows\.h|_WIN32_WINNT|HANDLE\b/i, "Windows only"],
  [/connect_socket|listen_socket|recv\s*\(/, "reads a socket"],
  [/^CWE401_/m, "leak: the ported owner frees on scope exit"],
  [/CWE135/, "void * to wide or narrow string"],
  [/structCharVoid|charVoid|type_overrun|overrun/i, "overflow from one struct field into the next"],
  [/^CWE12[12]\w*placement_new/m, "placement new into a smaller buffer"],
  [/^CWE457_/m, "uninitialized read: std::vector and std::array{} set every element"],
  [/^CWE665_/m, "uninitialized read: std::vector and std::array{} set every element"],
  [/^CWE758_/m, "uninitialized heap read: std::make_unique sets the value"],
  [/^CWE(588|843)_/m, "type confusion through void *"],
  [/^CWE761_/m, "moves the owning pointer itself (data++)"],
  [/\bunion\b/, "flow through a union of pointers"],
  [/dataVoidPtr|void \* data\b/, "flow through void *"],
  [/^(?:static |extern )?[\w ]+\*? ?\w*(?:bad|goodG2B|goodB2G)Data;/m, "flow through a mutable global"],
  [/^CWE690_\w*(fopen)/m, "FILE from fopen, NULL only if the open fails"],
  [/^CWE675_/m, "FILE * or file descriptor closed twice, not memory"],
  [/operator_equals|return_freed_ptr/, "one-off case"],
];

type Kind = "own" | "view" | "ptr" | "int";
type Sym = { k: "own" | "view" | "ptr" | "array" | "stack" | "raw" | "ref" | "owns" | "wrap"; t: string; n?: string };

export function portCase(files: Src[]): Ported {
  const src = files.map(f => ({ name: f.name, text: stripComments(f.text) }));
  const all = src.map(f => f.name + "\n" + f.text).join("\n");
  for (const [re, why] of SKIP) if (re.test(all)) return { skip: why };

  const cwe = /CWE(\d+)_/.exec(files[0].name)![1];
  // The case's data element type.
  let t = "";
  const tm = new RegExp(String.raw`^\s+(?:static )?(${T}) \* ?data;`, "m").exec(all) ??
             new RegExp(String.raw`\((${T}) \* ?&? ?data(?:Copy)?\)`).exec(all) ??
             new RegExp(String.raw`(?:vector|list)<(${T}) \*>`).exec(all);
  if (tm) t = tm[1];
  const freed = /(?:delete(?: ?\[\])? |free\(|fclose\()data\b/.test(all);
  let kind: Kind = !t ? "int" : freed ? "own" : cwe === "476" ? "ptr" : "view";
  if (t === "FILE" && kind !== "own") return { skip: "FILE used without a close" };
  if (cwe === "690" && /char|wchar_t/.test(t)) return { skip: "NULL from malloc of an array: a std::vector is never null" };
  const isArray = cwe !== "690" && new RegExp(String.raw`new ${T} ?\[|delete ?\[\]|\d+ ?\*? ?\(?sizeof|\(\d+\+1\)\*sizeof|ALLOCA\(\d|\[\d+(?:\+1)?\];`).test(
    all.split("\n").filter(l => /data|source/i.test(l) === true && /new |delete|alloc|ALLOCA|data\w*\[\d+/.test(l) && !/source\[|dest\[|data(?:Vector|Map|Array)\[/.test(l)).join("\n"));
  const box = kind === "own" && (!isArray || cwe === "762");
  if (cwe === "590" && isArray) return { skip: "free of a non-heap array: std::vector cannot take memory over" };
  if (cwe === "762" && /structType/.test(all)) return { skip: "one struct field holds both allocation kinds" };
  if (cwe === "762" && /virtual .*action/.test(all)) return { skip: "one virtual parameter takes both allocation kinds" };
  if (cwe === "762" && /char \* ?name;/.test(all)) return { skip: "one-off case" };

  // CWE 762: the owner's type follows how that function's data is released.
  // In Juliet the B2G functions pair the bad source with the matching release.
  const dealloc: Record<string, string> = {};
  if (cwe === "762") {
    let scope = "";
    for (const f of src) for (const l of f.text.split("\n")) {
      const fn = fnName(l); if (fn) scope = fn;
      const d = /^\s+(delete ?\[\]|delete\b|free\b)/.exec(l);
      if (d && /data/.test(l)) dealloc[/B2G/.test(scope) ? "B2G" : "x"] = d[1].replace(" ", "");
    }
  }
  const strEnds = t === "char" || t === "wchar_t";
  const ownT = (scope: string): string => {
    if (t === "FILE") return "juliet::File";
    if (cwe === "762") {
      const d = dealloc[/B2G/.test(scope) ? "B2G" : "x"];
      return d === "free" ? `juliet::FreeBox<${t}>` : d === "delete[]" ? `std::unique_ptr<${t}[]>` : `std::unique_ptr<${t}>`;
    }
    return isArray ? `std::vector<${t}>` : `std::unique_ptr<${t}>`;
  };
  const dataT = (scope: string) => kind === "own" ? ownT(scope) : kind === "view" ? `std::span<${t}>` : kind === "ptr" ? (t === "char" || t === "wchar_t" ? `const ${t} *` : `${t} *`) : "int";
  const nul = (scope: string) => kind === "ptr" || (kind === "own" && !isArray) || cwe === "762" ? "nullptr" : `${dataT(scope)}()`;

  // Functions and methods that take the data by reference: their arguments stay lvalues.
  const byRef = new Set<string>();
  const byVal = new Set<string>();
  for (const m of all.matchAll(new RegExp(String.raw`(\w+)\s*\(([^()]*\bdata\w*(?:\[\])?)\)\s*(?:const)?\s*[;{\n]`, "g"))) {
    const p = m[2];
    if (/^\s*(?:vector|list|map|structType)\b/.test(p)) byVal.add(m[1]);
    else if (new RegExp(String.raw`^\s*${T} \* ?\*|^\s*${T} \* ?&|^\s*${T} &|\[\]$`).test(p) || (kind === "int" && /^\s*int \* ?data/.test(p))) byRef.add(m[1]);
    else if (new RegExp(String.raw`^\s*${T} \* ?data`).test(p)) byVal.add(m[1]);
  }
  for (const m of all.matchAll(/(\w+)\s*\((?:structType myStruct|\w*structType \w+)\)/g)) byVal.add(m[1]);
  const moves = kind === "own";
  const mv = (e: string) => (moves ? `std::move(${e})` : e);

  const out: Src[] = [];
  for (const f of src) {
    if (!/\.(cpp|h)$/.test(f.name)) return { skip: "C file" };
    let scope = f.name, fnStart = -1;
    let syms = new Map<string, Sym>();
    let hoisted = new Map<string, string>();
    const res: string[] = [];
    let text = f.text.replace(/#ifdef _WIN32\n([\s\S]*?)#endif/g, (_, b) => {
      const e = b.split("#else\n")[1] ?? ""; return e;
    }).replace(/#ifndef _WIN32\n([\s\S]*?)#endif/g, "$1");
    const lines = text.split("\n");
    let made = false;
    const flush = () => { made = false; if (fnStart >= 0 && hoisted.size) res.splice(fnStart + 1, 0, ...[...hoisted.values()].map(s => "    " + s)); hoisted = new Map(); };

    for (let i = 0; i < lines.length; i++) {
      let l = lines[i];
      if (/^\s*$/.test(l)) continue;
      if (/^\s*#/.test(l)) {
        if (/define (SNPRINTF|GOOD_SINK|BAD_SINK)/.test(l)) continue;
        if (/^#include <(wchar|wctype)\.h>/.test(l)) continue;
        if (/std_testcase\.h/.test(l)) l = '#include "juliet_port.hpp"';
        res.push(l); continue;
      }
      const fn = fnName(l);
      if (fn) { if (/^\S/.test(l)) { scope = fn; if (!/;\s*$/.test(l)) { flush(); syms = new Map(); fnStart = res.length + 1; } } }
      const cl = /^class (\w+)/.exec(l); if (cl) scope = cl[1];

      // --- control flags ---
      l = l.replace(/^(static )?int ((?:bad|good\w*?)(?:Static|Global)) = 0;/, "$1std::atomic<int> $2{0};")
           .replace(/^extern int ((?:bad|good\w*?)(?:Static|Global));/, "extern std::atomic<int> $1;")
           .replace(/^static int (static(?:True|False|Five)) = (\d);/, "static const int $1 = $2;")
           .replace(/\bglobalTrue\b/g, "juliet::gTrue()").replace(/\bglobalFalse\b/g, "juliet::gFalse()").replace(/\bglobalFive\b/g, "juliet::gFive()");
      if (/srand\(/.test(l)) continue;
      // variant 18: a goto to the next statement
      if (/^\s*goto \w+;/.test(l) && new RegExp("^\\s*" + /goto (\w+)/.exec(l)![1] + ":\\s*$").test(lines.slice(i + 1).find(x => x.trim()) ?? "")) { lines[lines.indexOf(lines.slice(i + 1).find(x => x.trim())!, i + 1)] = ""; continue; }
      // CWE 476: the temporary owner and data are one owner
      if (cwe === "476" && kind === "own") {
        if (/^\s+data = tmpData;/.test(l)) continue;
        l = l.replace(new RegExp(String.raw`${T} \* ?tmpData = new`), "data = new").replace(/\btmpData->/, "data->");
      }

      // --- null checks of an allocation that cannot return null ---
      if (/^\s*if \((\w+) == NULL\) ?\{ ?exit\(-1\); ?\}/.test(l)) continue;

      // --- input ---
      l = l.replace(/fgets\((\w+), ([^,]+), stdin\) != NULL/, "juliet::fgets($1, $2)")
           .replace(/fscanf\s*\(stdin, "%d", &(\w+)\)/, "juliet::scanInt($1)")
           .replace(/\bRAND32\(\)/g, "juliet::rand32()");
      if (/\b(fscanf|getenv|fopen\("[^B]|scanf)\b/.test(l) && !/juliet::/.test(l)) return { skip: "reads a file or the environment" };

      const P = String.raw`${T} ?\*`;
      const DT = dataT(scope), nn_ = box ? " JULIET_NULLABLE" : "";
      let m: RegExpExecArray | null;
      const rx = (s: string) => new RegExp(s);

      // --- the data variable and what aliases it ---
      if (kind !== "int") {
        // containers of the pointer, for flow variants 66 and 72-74
        l = l.replace(rx(String.raw`(vector|list)<${P}>`), (_, c) => `std::${c}<${DT}>`)
             .replace(rx(String.raw`map<int, ${P}>`), () => `std::map<int, ${DT}>`)
             .replace(rx(String.raw`^(\s*)${P} (dataArray)\[5\];`), (_, a, b) => `${a}std::array<${DT}, 5> ${b}{};`)
             .replace(rx(String.raw`${P} dataArray\[\]`), () => `std::array<${DT}, 5> &dataArray`);
        if ((m = /^(\s*)(dataVector|dataList)\.(insert\(.*, data\)|push_back\(data\));/.exec(l))) {
          // An owner cannot be stored three times: the sink reads the last one.
          const last = !/dataVector\.insert|dataList\.push_back/.test(lines.slice(i + 1).find(x => x.trim()) ?? "");
          res.push(`${m[1]}${m[2]}.push_back(${moves && !last ? (nul(scope) === "nullptr" ? "nullptr" : nul(scope)) : mv("data")});`); continue;
        }
        if ((m = /^(\s*)dataMap\[(\d)\] = data;/.exec(l))) {
          if (moves && m[2] !== "2") continue;
          res.push(`${m[1]}dataMap[${m[2]}] = ${mv("data")};`); continue;
        }
        // struct field, variant 67
        l = l.replace(rx(String.raw`^(\s+)${P} structFirst;`), (_, a) => `${a}${DT}${nn_} structFirst;`);
        if (kind !== "own") {
          if (/^typedef struct _structType/.test(l)) l = "typedef struct [[clang::lifetime_params(a)]] _structType";
          l = l.replace(/^(\s+)(std::span<\w+>|const \w+ \*|\w+ \*) structFirst;/, "$1[[clang::lifetime(a)]] $2 structFirst;");
          if (/^\s+structType myStruct;/.test(l)) continue;
          l = l.replace(/^(\s+)myStruct\.structFirst = data;/, "$1structType myStruct{data};");
        }
        // data declared, or passed
        l = l.replace(rx(String.raw`^(\s+)${P} ?data;`), (_, a) => `${a}${DT}${/\.h$/.test(f.name) ? nn_ : ""} data${kind === "ptr" ? " = nullptr" : ""};`)
             .replace(rx(String.raw`^(\s+)${P} ?\* ?(dataPtr\w*) = &data;`), (_, a, b) => (syms.set(b, { k: "ref", t }), `${a}${DT}${nn_} &${b} = data;`))
             .replace(rx(String.raw`^(\s+)${P} ?& ?(dataRef) = data;`), (_, a, b) => `${a}${DT}${nn_} &${b} = data;`)
             .replace(rx(String.raw`^(\s+)${P} (data(?:Copy)?) = \*?\(?(dataRef|dataCopy|dataPtr\w*|data|dataArray\[2\]|dataVector\[2\]|dataMap\[2\]|dataList\.back\(\)|myStruct\.structFirst)\)?;`),
                      (_, a, b, c) => `${a}${DT} ${b} = ${/^data(List|Vector|Map|Array)\b/.test(c) && moves ? `std::exchange(${c}, ${nul(scope)})` : mv(c)};`)
             .replace(/^(\s+)\*(dataPtr\w*) = data;/, (_, a, b) => `${a}${b} = ${mv("data")};`)
             .replace(/^(\s+)(dataArray\[2\]|myStruct\.structFirst) = data;/, (_, a, b) => `${a}${b} = ${mv("data")};`)
             .replace(/^(\s+)data = dataCopy;/, (_, a) => `${a}data = ${mv("dataCopy")};`)
             .replace(/^(\s+)(?:this->)?data = NULL;/, (_, a) => `${a}data = ${nul(scope)};`);
        // parameters and return types
        l = l.replace(rx(String.raw`(\(|, )${P} ?\* ?(dataPtr|data)\)`), (_, a, b) => `${a}${DT}${nn_} &${b})`)
             .replace(rx(String.raw`(\(|, )${P} ?& ?(data)\)`), (_, a, b) => `${a}${DT}${nn_} &${b})`)
             .replace(rx(String.raw`(\(|, )${P} ?(data(?:Copy)?)\)`), (_, a, b) => `${a}${DT} ${b})`)
             .replace(rx(String.raw`^(static )?${P} ?(\w+\()`), (_, a, b) => `${a ?? ""}${DT} ${b}`)
             .replace(rx(String.raw`\(\*funcPtr\) \(${P}\)`), () => `(*funcPtr) (${DT})`);
      } else {
        l = l.replace(/^(\s+)int \* ?(dataPtr\w*) = &data;/, "$1int &$2 = data;")
             .replace(/^(\s+)int data = \*(dataPtr\w*);/, "$1int data = $2;")
             .replace(/^(\s+)\*(dataPtr\w*) = data;/, "$1$2 = data;")
             .replace(/(\(|, )int \* ?(dataPtr)\)/, "$1int &$2)")
             .replace(/^(\s*)int dataArray\[5\];/, "$1std::array<int, 5> dataArray{};")
             .replace(/int dataArray\[\]/, "std::array<int, 5> &dataArray")
             .replace(/dataVector\.insert\(dataVector\.end\(\), 1, data\)/, "dataVector.push_back(data)")
             .replace(/\b(vector|list|map)</g, (s, c) => `std::${c}<`);
      }
      if (kind === "int" && /\.h$/.test(f.name)) l = l.replace(/^(\s+)int data;/, "$1int data = 0;");
      if (/dataPtr/.test(l)) l = l.replace(/&data\b(?=\))/, "data");

      // --- buffers ---
      // T name[N];  T name[N] = init;  static T name[N];
      if ((m = rx(String.raw`^(\s+)(static )?(${T}) (\w+)\[([^\]]*)\](?: = (.*))?;`).exec(l)) && !/dataArray/.test(l)) {
        const [, ind, st, et, name, n, init] = m;
        if (name === "dataBuffer" && cwe === "590") { syms.set(name, { k: "stack", t: et, n }); res.push(l); continue; }
        let v = "{}", len = n;
        if (init && !/^(""|L""|\{ ?0 ?\}|\{ ?'\\0' ?\})$/.test(init)) {
          if (!/^L?"|^[A-Z_]+$/.test(init)) return { skip: "array initializer" };
          len = n || `(sizeof(${init}) / sizeof(${et}))`;
          v = ` = juliet::lit<${len}>(${init})`;
        }
        syms.set(name, { k: "array", t: et, n: len });
        const decl = `${st ? "static " : ""}std::array<${et}, ${len}> ${name}${v};`;
        // A view outlives the block that declares its buffer only in Juliet's
        // leaked or static buffers; for those the owner moves to the function.
        if (kind === "view" && /^data\w*Buffer$/.test(name) && ind.length > 4) { if (st) return { skip: "static buffer" }; hoisted.set(name, decl); continue; }
        res.push(ind + decl); continue;
      }
      // T * name = new T[N] / malloc / ALLOCA, and data = the same
      if (/^\s+data = new /.test(l)) made = true;
      const newRe = rx(String.raw`^(\s+)(?:(${T}) \* ?)?(?:this->)?(\w+) = (new (${T})(?: ?\[([^\]]+)\])?|\((${T}) \*\)\s*(malloc|calloc|realloc|ALLOCA)\((.+)\)|(strdup|wcsdup)\((\w+)\)|fopen\(.*\));`);
      if ((m = newRe.exec(l))) {
        const [, ind, declT, name, expr, nt, nn, ct, cf, cargs, dup, dupArg] = m;
        const et = declT ?? t;
        const isData = name === "data";
        if (cf === "ALLOCA") {
          if (cwe === "590") { syms.set(name, { k: "raw", t: et }); res.push(l); continue; }
          const n = `(${cargs}) / sizeof(${et})`;
          syms.set(name, { k: "array", t: et, n });
          const decl = `std::array<${et}, ${n}> ${name}{};`;
          if (isData && !declT) { // data = (T *)ALLOCA(...): name the buffer
            const b = `dataStorage${i}`; hoisted.set(b, `std::array<${et}, ${n}> ${b}{};`); res.push(`${ind}data = ${b};`); continue;
          }
          if (ind.length > 4) hoisted.set(name, decl); else res.push(ind + decl);
          continue;
        }
        if (cwe === "762" && (isData || name === "dataCopy")) {
          const own = ownT(scope), free = own.startsWith("juliet::Free");
          const bytes = cf === "calloc" ? cargs.replace(",", " *") : cf === "realloc" ? cargs.replace(/^[^,]*,/, "") : cargs;
          let rhs: string;
          if (dup) rhs = free ? `juliet::dupFree<${t}>(${dupArg})` : `${own}(${dup}(${dupArg}.data()))`;
          else if (cf) rhs = free ? `juliet::makeFree<${t}>(${bytes})` : `${own}(static_cast<${t} *>(${cf}(${cargs.replace(/\bdata\b/, "nullptr")})))`;
          else if (nn && own.endsWith("[]>")) rhs = `std::make_unique<${t}[]>(${nn})`;
          else if (!nn && own === `std::unique_ptr<${t}>`) rhs = `std::make_unique<${t}>()`;
          else rhs = `${own}(${expr})`; // the mismatch: another allocator's memory handed to this owner
          res.push(`${ind}data = ${rhs};`); continue;
        }
        if (dup) return { skip: "strdup" };
        let rhs: string, ty: string;
        if (/^fopen/.test(expr)) { ty = "juliet::File"; rhs = "juliet::openFile()"; }
        else if (nt && !nn) { ty = `std::unique_ptr<${nt}>`; rhs = `std::make_unique<${nt}>()`; }
        else if (nt) { ty = `std::vector<${nt}>`; rhs = `std::vector<${nt}>(${nn})`; }
        else {
          const bytes = cf === "calloc" ? cargs.replace(",", " *") : cf === "realloc" ? cargs.replace(/^[^,]*,/, "") : cargs;
          if (isArray || !isData && /\d/.test(bytes)) { ty = `std::vector<${ct}>`; rhs = `juliet::alloc<${ct}>(${bytes})`; }
          else { ty = `std::unique_ptr<${ct}>`; rhs = cwe === "690" ? `juliet::failAlloc<${ct}>()` : `std::make_unique<${ct}>()`; }
        }
        if (declT) {
          syms.set(name, { k: "owns", t: et });
          if (kind === "view" && ind.length > 4 && /^data/.test(name)) { hoisted.set(name, `${ty} ${name};`); res.push(`${ind}${name} = ${rhs};`); }
          else res.push(`${ind}${ty} ${name} = ${rhs};`);
        } else res.push(`${ind}${name} = ${rhs};`);
        continue;
      }
      // placement new (CWE 590)
      if ((m = rx(String.raw`^(\s+)(${T}) \* ?(\w+) = (new\(\w+\) \w+);`).exec(l))) {
        syms.set(m[3], { k: "owns", t: m[2] });
        res.push(`${m[1]}std::unique_ptr<${m[2]}> ${m[3]} = std::unique_ptr<${m[2]}>(${m[4].replace(/\((\w+)\)/, "($1.data())")});`); continue;
      }
      // one local whose address data takes
      if ((m = rx(String.raw`^\s+(?:static )?(${T}) (dataBuffer|tmpData)( = .*)?;`).exec(l))) { syms.set(m[2], { k: "stack", t: m[1] }); if (!m[3]) l = l.replace(";", "{};"); }
      // data = X;  data = X - 8;  data = &X;
      if (kind !== "int" && (m = /^(\s+)data = (&?)(\w+)(?: ([-+]) (\d+))?;/.exec(l)) && syms.has(m[3])) {
        const [, ind, amp, name, op, k] = m, s = syms.get(name)!;
        if (kind === "view") res.push(`${ind}data = ${op ? `juliet::offset<${t}>(${name}, ${op}${k})` : name};`);
        else if (kind === "ptr") {
          if (!amp) return { skip: "NULL case over a buffer" };
          res.push(`${ind}data = juliet::addr(${name});`);
        } else if (op) return { skip: "owner moved inside its buffer" };
        else if (s.k === "owns") res.push(`${ind}data = std::move(${name});`);
        else res.push(`${ind}data = ${ownT(scope)}(${amp}${name});`); // CWE 590: memory that is not from new
        continue;
      }
      if (kind === "ptr" && strEnds) l = l.replace(/\bdata\[0\]/, "*data");
      if (kind === "ptr" && !strEnds) l = l.replace(/\bdata\[0\]/, "*data");
      if (kind === "own" && !isArray) l = l.replace(/\bdata\[0\]\./, "data->").replace(/\bdata\[0\]/, "*data");

      if (box) l = l.replace(/\bdata != NULL/, "data").replace(/\bdata == NULL/, "!data");
      // Safe C++ requires a null test before an owner that came from elsewhere is
      // used. Added where the bug is not the null itself (CWE 476, 690).
      if (box && !/^(476|690)$/.test(cwe) && /\*data\b|data->|printStructLine\(data\)/.test(l) && /^\s/.test(l) && !(made && /_01\./.test(f.name))) res.push("    if (!data) return;");
      if (/^\s+virtual .*action.*= 0;/.test(l)) res.push(`    virtual ~${scope}() = default;`);
      // --- release ---
      if ((m = /^(\s*)(?:delete ?(?:\[\] ?)?(\w+)|free\((\w+)\)|fclose\((\w+)\));/.exec(l))) {
        res.push(`${m[1]}juliet::release(std::move(${m[2] ?? m[3] ?? m[4]}));`); continue;
      }
      // objects of variants 82 and 84
      if ((m = /^(\s+)(\w+) ?\* ?(baseObject|badObject|goodG2BObject|goodB2GObject|\w*Object) =\s+new (\w+)(\(data\))?;/.exec(l))) {
        res.push(`${m[1]}std::unique_ptr<${m[2]}> ${m[3]} = std::make_unique<${m[4]}>(${m[5] ? mv("data") : ""});`); continue;
      }
      if ((m = /^(\s+)(\w+_(?:bad|goodG2B|goodB2G)) (\w+)\(data\);/.exec(l))) { res.push(`${m[1]}${m[2]} ${m[3]}(${mv("data")});`); continue; }

      // --- calls that hand data on ---
      l = l.replace(/^(\s+)((?:data = )?)((?:\w+(?:\.|->))?)(\w+)\((&?)(data|dataVector|dataList|dataMap|dataArray|myStruct)\);/, (s, ind, asg, obj, callee, amp, arg) => {
        if (/^print/.test(callee)) return s;
        if (byRef.has(callee) || amp) return `${ind}${asg}${obj}${callee}(${arg});`;
        if (byVal.has(callee) || callee === "funcPtr" || callee === "action") return `${ind}${asg}${obj}${callee}(${mv(arg)});`;
        return s;
      });

      // --- library calls ---
      l = l.replace(/sizeof\((\w+)\)/g, (s, v) => { const y = syms.get(v); return y?.k === "array" ? `((${y.n}) * sizeof(${y.t}))` : v === "data" && kind !== "int" ? `sizeof(${t} *)` : s; });
      if (/sizeof\(\*/.test(l)) return { skip: "sizeof of a dereference" };
      l = l.replace(/^(\s+)(?:SNPRINTF|snprintf|swprintf)\((\w+), (.+), L?"%l?s", (\w+)\);/, "$1juliet::snprintf($2, $3, $4);");
      if (/\b(SNPRINTF|snprintf|swprintf|sprintf)\b/.test(l) && !/juliet::snprintf/.test(l)) return { skip: "formatted print" };
      l = l.replace(/(?<![\w:])(memcpy|memmove|memset|wmemset|strcpy|strncpy|strcat|strncat|strlen|wcslen|wcscpy|wcsncpy|wcscat|wcsncat|atoi)\s*\(/g, "juliet::$1(");
      l = l.replace(/juliet::wcs(len|n?cpy|n?cat)\(/g, "juliet::str$1(");
      l = l.replace(/(?<![\w:])printStructLine\((?:&(\w+\[\d+\])|(\w+))\)/g, (_, a, b) => `juliet::printStructLine(${a ?? "*" + b})`).replace(/(?<![\w:])printStructLine\(&\*data\)/g, "juliet::printStructLine(*data)");
      l = l.replace(/(?<![\w:])printLine\((\w+)\)/g, "juliet::printBuf($1)").replace(/(?<![\w:])printWLine\((\w+)\)/g, "juliet::printWBuf($1)");
      l = l.replace(/(?<![\w:])(print\w+Line|printLine|globalReturns\w+)\s*\(/g, "juliet::$1(");
      res.push(l);
    }
    flush();
    out.push({ name: f.name, text: res.join("\n") + "\n" });
  }
  return { files: out };
}

function fnName(l: string): string {
  const m = /^\s*(?:[\w:<>*& ]+[ *&])?~?((?:\w+::)*~?\w+)\s*\([^;]*\)\s*(?:const)?\s*;?\s*$/.exec(l);
  if (!m || /^\s*(if|for|while|switch|return|else)\b/.test(l) || (/;\s*$/.test(l) && /^\s/.test(l))) return "";
  return m[1];
}

// bun port.ts <case files...>: print the port, or why there is none.
if (import.meta.main) {
  const r = portCase(process.argv.slice(2).map(p => ({ name: basename(p), text: readFileSync(p, "latin1") })));
  if ("skip" in r) console.log("SKIP: " + r.skip);
  else for (const f of r.files) console.log(`// ==== ${f.name}\n${f.text}`);
}
