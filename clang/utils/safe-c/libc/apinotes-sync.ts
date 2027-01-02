// safec-libc-darwin.apinotes repeats entries from safec-libc.apinotes for macOS,
// where the main file does not load. Each repeated function must match its main
// entry exactly, so a fix to one cannot leave the other wrong. One exception:
// Apple's SDK states sizes in its headers, so a darwin entry may carry only the
// MustUseResult line of a main entry that also has sizes (must-use.ts writes both).
const fs = require("fs");
const dir = `${import.meta.dir}/../../../lib/Headers`;
function parse(file: string): Map<string, string> {
  const m = new Map<string, string>();
  let cur = "";
  for (const line of fs.readFileSync(`${dir}/${file}`, "utf8").split("\n")) {
    const n = line.match(/^\s*- Name:\s*(\S+)/);
    if (n) { cur = n[1]; m.set(cur, ""); continue; }
    if (cur && /^\s{4,}\S/.test(line)) m.set(cur, m.get(cur) + line.trim() + "\n");
  }
  return m;
}
const darwin = parse("safec-libc-darwin.apinotes"), main = parse("safec-libc.apinotes");
const mustUse = "MustUseResult: true\n";
let bad = 0;
for (const [name, body] of darwin) {
  if (!main.has(name)) { console.log(`${name}: in the darwin file only`); bad++; }
  else if (main.get(name) !== body && !(body === mustUse && main.get(name)!.startsWith(mustUse))) { console.log(`${name}: darwin entry differs from safec-libc.apinotes`); bad++; }
}
if (darwin.size === 0) { console.log("no entries parsed from safec-libc-darwin.apinotes"); bad++; }
console.log(`apinotes: ${darwin.size - bad} of ${darwin.size} darwin entries match safec-libc.apinotes`);
process.exit(bad ? 1 : 0);
