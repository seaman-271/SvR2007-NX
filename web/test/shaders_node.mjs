// Compares the page's shaders with a native build's: node web/test/shaders_node.mjs PAC_DIR XEX_IMAGE NATIVE_GLSL_DIR
import './node_page.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { bytes, text } from '../site/lib/fetch.js';
import { workerPool, uamCompile, glslMaker } from '../site/lib/pool.js';
import * as sh from '../site/lib/shaders.js';
import createBpe from '../site/wasm/bpe_shaders.mjs';
import createTr from '../site/wasm/renut_hlsl.mjs';
const [,, pac, image, native, out] = process.argv; const t0 = Date.now(); const say = (...a) => console.log(((Date.now() - t0) / 1000).toFixed(1), ...a);
const walk = (d) => fs.readdirSync(d, { withFileTypes: true }).flatMap((e) => (e.isDirectory() ? walk(path.join(d, e.name)) : [path.join(d, e.name)]));
const bpe = await createBpe(); const list = process.env.FILES ? process.env.FILES.split(',').map((f) => path.join(pac, f)) : walk(pac).filter((f) => f.endsWith('.pac'));
async function* files() { yield { path: 'default.xex', data: fs.readFileSync(image) }; for (const f of list) yield { path: f, data: fs.readFileSync(f) }; }
let last = 0; const fresh = [];
const containers = await sh.findShaders(bpe, files(), (p, n) => { if (n > last) fresh.push(`${path.relative(pac, p)}:${n - last}`); last = n; });
say(containers.length, 'containers', bpe._bad(), 'bad blocks', fresh.join(' '));
const start = (file, n) => Promise.all(Array.from({ length: n }, () => new Promise((ok) => { const w = new Worker(new URL('../site/' + file, import.meta.url)); w.addEventListener('message', () => ok({ w, post: (m, t) => w.postMessage(m, t), onMessage: (cb) => w.addEventListener('message', ({ data }) => cb(data)) }), { once: true }); })));
const N = 6; const gw = await start('glsl_worker.js', N); say('glsl workers up');
const tr = await createTr({ print: () => {}, printErr: () => {} });
const shaders = await sh.translateShaders(tr, await bytes('./py/shader_common.h'), containers, glslMaker(workerPool(gw)));
gw.forEach((x) => x.w.terminate()); say(shaders.length, 'shaders');
let same = 0; const diff = []; for (const s of shaders) { const f = path.join(native, s.name + '.glsl'); if (fs.existsSync(f) && fs.readFileSync(f, 'utf8') === s.glsl) same++; else diff.push(s.name); }
console.log('GLSL the same as native:', same, 'different:', diff.length, diff.slice(0, 6), 'native has', fs.readdirSync(native).length);
const uw = await start('uam_worker.js', N);
const made = await sh.compileVariants(await text('./release/variants.txt'), shaders, uamCompile(workerPool(uw))); uw.forEach((x) => x.w.terminate());
say('variants', made.count, 'of', made.total, made.file.length);
const pack = sh.glslPackage(shaders); fs.mkdirSync(out, { recursive: true });
fs.writeFileSync(out + '/glsl.bin', pack); fs.writeFileSync(out + '/prepared.bin', made.file); fs.writeFileSync(out + '/shaders.cpp', sh.shaderSource(shaders, pack.length, made.file.length));
for (const s of shaders) if (diff.includes(s.name)) fs.writeFileSync(out + '/' + s.name + '.glsl', s.glsl);
