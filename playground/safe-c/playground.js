// Safe C and Safe C++ playground: loads clang.wasm.gz once, then compiles the editor contents
// twice per change (with -fsafe-c or -fsafe-cxx, and as plain C or C++) in short-lived workers
// (see worker.js). Each panel shows the exact command it ran (args.js).
'use strict';

const $ = (id) => document.getElementById(id);
const editor = CodeEditor.create($('editor'), { tabSize: 2 });
const statusEl = $('status');
const picker = $('examples');

// --- language ------------------------------------------------------------------------------

let lang = 'cpp';
// How the safe panel checks indexes: 'runtime' or 'proven' (args.js).
let bounds = 'runtime';
const FIRST_EXAMPLE = { c: 'move.c', cpp: 'vector_ref.cpp' };
const TITLES = {
  c: { safe: 'Safe C', plain: 'plain C (same code)' },
  cpp: { safe: 'Safe C++', plain: 'plain C++ (same code)' },
};
// The resource dir is only known inside the worker; until the first compile answers, the
// command shows clang's current major version, then the real arguments the worker ran.
const RESOURCE_DIR_GUESS = '/lib/clang/24';

function showCommands() {
  for (const k of ['safe', 'plain']) {
    const a = compileArgs(RESOURCE_DIR_GUESS, k === 'safe', lang, bounds);
    $(`cmd-${k}`).textContent = `clang ${a.join(' ')}`;
  }
}

function setLang(l) {
  lang = l;
  for (const b of document.querySelectorAll('[data-lang-button]')) {
    b.setAttribute('aria-pressed', String(b.dataset.langButton === l));
  }
  for (const o of picker.options) o.hidden = o.value === '' || o.dataset.lang !== l;
  for (const k of ['safe', 'plain']) $(`title-${k}`).textContent = TITLES[l][k];
  $('logo-safe').src = l === 'c' ? 'logo-c.svg' : 'logo-cxx.svg';
  editor.setMarkers([]);
  showCommands();
}

for (const b of document.querySelectorAll('[data-lang-button]')) {
  b.addEventListener('click', async () => {
    if (b.dataset.langButton === lang) return;
    setLang(b.dataset.langButton);
    history.replaceState(null, '', location.pathname + location.search);
    picker.value = FIRST_EXAMPLE[lang];
    await loadExample(picker.value);
  });
}

function setBounds(b) {
  bounds = BOUNDS.includes(b) ? b : 'runtime';
  for (const x of document.querySelectorAll('[data-bounds-button]')) {
    x.setAttribute('aria-pressed', String(x.dataset.boundsButton === bounds));
  }
  showCommands();
}

for (const x of document.querySelectorAll('[data-bounds-button]')) {
  x.addEventListener('click', () => {
    if (x.dataset.boundsButton === bounds) return;
    setBounds(x.dataset.boundsButton);
    compileNow();
  });
}

// --- loading -------------------------------------------------------------------------------

let wasm = null; // { module } when the browser compiled it, else { bytes }

// Until the compiler is ready, the panels show how loading is going (the status line alone
// is easy to miss, and a panel saying only 'waiting' looked stuck).
function loading(text, failed = false) {
  statusEl.textContent = text;
  for (const k of ['safe', 'plain']) {
    setVerdict(k, failed ? 'rejected' : 'pending', failed ? 'failed' : 'loading');
    $(`out-${k}`).textContent = text;
  }
}

// The safe-c-std headers, if the site serves a newer copy than the one built into the wasm
// (safe-c-std/index.json lists them). They change more often than the compiler is rebuilt.
let headers = {};
async function loadHeaders() {
  try {
    const list = await (await fetch('safe-c-std/index.json')).json();
    const texts = await Promise.all(list.map((n) => fetch(`safe-c-std/${n}`).then((r) => (r.ok ? r.text() : null))));
    list.forEach((n, i) => { if (texts[i] !== null) headers[n] = texts[i]; });
  } catch (e) {
    headers = {}; // none served: the built-in copies are used
  }
}

async function loadCompiler() {
  const headersLoaded = loadHeaders();
  const resp = await fetch('clang.wasm.gz');
  if (!resp.ok) throw new Error(`clang.wasm.gz: HTTP ${resp.status}`);
  const total = Number(resp.headers.get('content-length')) || 30e6;
  let got = 0;
  const mb = (n) => (n / 1e6).toFixed(1);
  const counter = new TransformStream({
    transform(chunk, ctl) {
      got += chunk.byteLength;
      loading(`downloading the compiler (once; the browser caches it): ${mb(got)} of ${mb(total)} MB`);
      ctl.enqueue(chunk);
    },
  });
  // GitHub Pages cannot serve the 107MB clang.wasm, so the page decompresses it here.
  const bytes = await new Response(
    resp.body.pipeThrough(counter).pipeThrough(new DecompressionStream('gzip'))).arrayBuffer();
  loading('preparing the compiler (a few seconds)');
  try {
    wasm = { module: await WebAssembly.compile(bytes) };
  } catch (e) {
    wasm = { bytes };
  }
  await headersLoaded;
}

// --- compiling -----------------------------------------------------------------------------

let generation = 0;
let running = [];

function runOnce(source, safe, gen) {
  return new Promise((resolve) => {
    const w = new Worker('worker.js');
    running.push(w);
    const finish = (r) => { w.terminate(); resolve(r); };
    w.onmessage = (e) => finish(e.data);
    w.onerror = (e) => finish({ exitCode: -1, output: `worker error: ${e.message || 'unknown'}` });
    setTimeout(() => finish({ exitCode: -1, output: 'the compiler did not answer in 60 s; this browser may not have the memory for it (try a desktop browser)' }), 60000);
    w.postMessage({ id: gen, safe, lang, bounds, code: source, headers,
      wasmModule: wasm.module, wasmBinary: wasm.bytes });
  });
}

async function compileNow() {
  if (!wasm) return;
  const gen = ++generation;
  running.forEach((w) => w.terminate());
  running = [];
  for (const k of ['safe', 'plain']) setVerdict(k, 'pending', 'compiling');
  statusEl.textContent = 'compiling';
  const source = editor.getValue();
  const t0 = performance.now();
  // One after the other: each clang instance reserves 256 MB, and two at once stalled phones.
  const safe = await runOnce(source, true, gen);
  if (gen !== generation) return; // a newer edit started its own compile
  show('safe', safe);
  if (safe.args) $('cmd-safe').textContent = `clang ${safe.args.join(' ')}`;
  if (editor.getValue() === source) editor.setMarkers(parseMarkers(safe.output)); // skip if edited meanwhile
  const plain = await runOnce(source, false, gen);
  if (gen !== generation) return;
  show('plain', plain);
  if (plain.args) $('cmd-plain').textContent = `clang ${plain.args.join(' ')}`;
  statusEl.textContent = `compiled in ${((performance.now() - t0) / 1000).toFixed(1)} s`;
}

let timer = 0;
function scheduleCompile() {
  clearTimeout(timer);
  timer = setTimeout(compileNow, 400);
}

// --- output --------------------------------------------------------------------------------

function esc(s) {
  return s.replace(/[&<>]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;' }[c]));
}

const DIAG = /^(.*?:\d+:\d+: |)(fatal error|error|warning|note)(: .*)$/;

function render(text) {
  return text.split('\n').map((line) => {
    const m = DIAG.exec(line);
    if (!m) return esc(line);
    const kind = m[2] === 'fatal error' ? 'error' : m[2];
    const loc = m[1] ? `<span class="loc">${esc(m[1])}</span>` : '';
    return `${loc}<span class="k-${kind}">${esc(m[2])}</span>${esc(m[3])}`;
  }).join('\n');
}

// Diagnostics in the user's file only (input.c or input.cpp); header diagnostics have another file name.
function parseMarkers(text) {
  const out = [];
  for (const line of text.split('\n')) {
    const m = /^input\.(?:c|cpp):(\d+):(\d+): (fatal error|error|warning|note): (.*)$/.exec(line);
    if (m) out.push({ line: +m[1], column: +m[2], severity: m[3] === 'fatal error' ? 'error' : m[3], message: m[4] });
  }
  return out;
}

function setVerdict(k, cls, text) {
  const el = $(`verdict-${k}`);
  el.className = `verdict ${cls}`;
  el.textContent = text;
}

// Whether Safe C rejected the code last shown, so plain clang accepting it can be marked as the miss.
let safeRejected = false;

function show(k, r) {
  const errors = r.output.split('\n').filter((l) => /^(.*?:\d+:\d+: )?(fatal )?error: /.test(l)).length;
  const ok = r.exitCode === 0 && errors === 0;
  if (k === 'safe') safeRejected = !ok;
  if (!ok) setVerdict(k, 'rejected', `rejected: ${errors || 1} error${errors === 1 ? '' : 's'}`);
  else if (k === 'plain' && safeRejected) setVerdict(k, 'missed', 'accepted: nothing caught');
  else setVerdict(k, 'accepted', 'accepted');
  const out = r.output.trim();
  $(`out-${k}`).innerHTML = out ? render(out) : '<span class="dim">no errors, no warnings</span>';
}

// --- editor --------------------------------------------------------------------------------

// Compiling is debounced; the editor clears stale underlines itself when the text changes.
editor.onChange(scheduleCompile);

function setCode(text) {
  editor.setValue(text);
}

async function loadExample(name) {
  const resp = await fetch(`examples/${name}`);
  setCode(resp.ok ? await resp.text() : `// could not load examples/${name}\n`);
}

picker.addEventListener('change', () => {
  if (picker.value) {
    history.replaceState(null, '', location.pathname + location.search);
    loadExample(picker.value);
  }
});

// --- share links: #code=<base64url>, or #code=d.<base64url> when deflate-raw compressed ----

function toB64url(bytes) {
  let s = '';
  for (let i = 0; i < bytes.length; i += 0x8000) s += String.fromCharCode(...bytes.subarray(i, i + 0x8000));
  return btoa(s).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
}

function fromB64url(s) {
  const bin = atob(s.replace(/-/g, '+').replace(/_/g, '/'));
  return Uint8Array.from(bin, (c) => c.charCodeAt(0));
}

async function pipeBytes(bytes, stream) {
  return new Uint8Array(await new Response(new Blob([bytes]).stream().pipeThrough(stream)).arrayBuffer());
}

async function encodeShare(text) {
  const raw = new TextEncoder().encode(text);
  if (typeof CompressionStream !== 'undefined') {
    try { return 'd.' + toB64url(await pipeBytes(raw, new CompressionStream('deflate-raw'))); } catch (e) {}
  }
  return toB64url(raw);
}

async function decodeShare(s) {
  if (s.startsWith('d.')) {
    return new TextDecoder().decode(await pipeBytes(fromB64url(s.slice(2)), new DecompressionStream('deflate-raw')));
  }
  return new TextDecoder().decode(fromB64url(s));
}

$('copy').addEventListener('click', async () => {
  try {
    await navigator.clipboard.writeText(editor.getValue());
    statusEl.textContent = 'code copied';
  } catch (e) {
    statusEl.textContent = 'the browser blocked copying';
  }
});

$('share').addEventListener('click', async () => {
  const url = `${location.origin}${location.pathname}${location.search}#lang=${lang}${bounds === 'proven' ? '&bounds=proven' : ''}&code=${await encodeShare(editor.getValue())}`;
  history.replaceState(null, '', url);
  picker.value = '';
  try {
    await navigator.clipboard.writeText(url);
    statusEl.textContent = 'link copied';
  } catch (e) {
    statusEl.textContent = 'link is in the address bar';
  }
});

// Links made before C++ was added have no lang= and are C. A link without bounds= checks at run
// time, so every link made before the switch existed still shows what it showed.
async function codeFromHash() {
  const m = /^#(?:lang=(c|cpp)&)?(?:bounds=(runtime|proven)&)?code=(.+)$/.exec(location.hash);
  if (!m) return null;
  try { return { lang: m[1] || 'c', bounds: m[2] || 'runtime', code: await decodeShare(m[3]) }; } catch (e) { return null; }
}

window.addEventListener('hashchange', async () => {
  const shared = await codeFromHash();
  if (shared !== null) { setLang(shared.lang); setBounds(shared.bounds); picker.value = ''; setCode(shared.code); }
});

// --- start ---------------------------------------------------------------------------------

(async () => {
  const shared = await codeFromHash();
  if (shared !== null) {
    setLang(shared.lang);
    setBounds(shared.bounds);
    picker.value = '';
    setCode(shared.code);
  } else {
    setLang('cpp');
    picker.value = FIRST_EXAMPLE.cpp;
    await loadExample(FIRST_EXAMPLE.cpp);
  }
  try {
    await loadCompiler();
    compileNow();
  } catch (e) {
    loading(`could not load the compiler: ${e.message}. It needs a recent desktop browser (Chrome, Firefox, Safari 16.4+) with about 1 GB of memory free.`, true);
  }
})();
