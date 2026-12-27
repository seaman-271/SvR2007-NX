// SPDX-License-Identifier: GPL-3.0-or-later
// Builds svr2007-nx.nro from the player's disc:
//   default.xex -> the program's image -> C++ (codegen_worker.js) -> the Python steps (post_worker.js) -> Clang, file by file
//   the shaders of default.xex and _startup.pac -> GLSL and compiled variants (lib/shaders.js)
//   LLD with the port's own parts -> NRO
// The pool of workers is after PathofRadiance-NX's lib/build.js.
import createLzx from '../wasm/lzx.mjs';
import createBpe from '../wasm/bpe_shaders.mjs';
import createTranslator from '../wasm/renut_hlsl.mjs';
import { bytes, text } from './fetch.js';
import { elfToNro } from './nro.js';
import { glslMaker, uamCompile, workerPool } from './pool.js';
import { compileVariants, findShaders, glslPackage, shaderSource, translateShaders } from './shaders.js';
import { readXexImage } from './xex.js';

export class Cancelled extends Error {}
const root = new URL('../', import.meta.url);
const start = (file) => new Worker(new URL(file, root), { type: 'module' });
const encode = (s) => new TextEncoder().encode(s);

/** One message to a new worker; resolves with its last answer. onMessage sees the others. */
function ask(file, message, signal, onMessage = () => {}, transfer = []) {
  return new Promise((resolve, reject) => {
    if (signal?.aborted) return reject(new Cancelled());
    const worker = start(file);
    const finish = (settle, value) => {
      worker.terminate();
      signal?.removeEventListener('abort', abort);
      settle(value);
    };
    const abort = () => finish(reject, new Cancelled());
    signal?.addEventListener('abort', abort);
    const crash = (m) => finish(reject, Object.assign(new Error(m), { crash: true }));
    worker.onerror = (event) => crash(event.message || 'the browser stopped a build step');
    worker.onmessageerror = () => crash('the browser could not pass on a result');
    worker.onmessage = ({ data }) => {
      if (data.crash) return crash(data.crash);
      if (data.error) return finish(reject, new Error(data.error));
      if (data.files || data.code !== undefined) return finish(resolve, data);
      onMessage(data);
    };
    worker.postMessage(message, transfer);
  });
}

async function tool(module, args, files, want, signal) {
  const r = await ask('lib/tool_worker.js', { module, args, files, want }, signal);
  if (r.code !== 0) throw new Error(`${args[0]} stopped (${r.code})\n${r.stderr.slice(-3000)}`);
  return new Map(r.files);
}

/** Runs the jobs `size` at a time, the biggest first. One that crashes (memory) gets a second try at the end, alone. */
async function lanes(jobs, size, work, onDone) {
  const queue = [...jobs].sort((a, b) => b.weight - a.weight);
  const again = [];
  let done = 0;
  let failed = false;
  const lane = async () => {
    while (queue.length && !failed) {
      const job = queue.shift();
      try {
        await work(job);
        onDone(++done, jobs.length);
      } catch (error) {
        if (!error.crash) {
          failed = true;
          throw error;
        }
        again.push(job);
      }
    }
  };
  await Promise.all(Array.from({ length: Math.min(size, jobs.length) }, lane));
  for (const job of again) {
    await work(job);
    onDone(++done, jobs.length);
  }
}

/** The program's image as the code generator wants it. view: image_view.txt, whose W lines are the words the loader writes. */
export async function programImage(xex, view) {
  const lzx = await createLzx({ print: () => {}, printErr: () => {} });
  const { image } = await readXexImage(xex, async (packed, bits, size) => {
    lzx.FS.writeFile('/in', packed);
    if (lzx.callMain(['/in', '/out', String(bits), String(size)])) throw new Error('could not unpack default.xex');
    return lzx.FS.readFile('/out');
  });
  const base = parseInt(/^B (\S+)/m.exec(view)[1], 16);
  const words = new DataView(image.buffer, image.byteOffset);
  for (const [, at, value] of view.matchAll(/^W (\S+) (\S+)/gm)) words.setUint32(parseInt(at, 16) - base, parseInt(value, 16));
  return image;
}

async function helpers(file, count, signal) {
  const all = Array.from({ length: count }, () => start(file));
  const stop = () => all.forEach((w) => w.terminate());
  signal?.addEventListener('abort', stop);
  try {
    const ready = await Promise.all(all.map((w) => new Promise((resolve, reject) => {
      w.onerror = (event) => reject(new Error(`${file}: ${event.message || 'could not start'}`));
      w.addEventListener('message', () => resolve({
        post: (m, transfer) => w.postMessage(m, transfer),
        onMessage: (f) => w.addEventListener('message', ({ data }) => f(data)),
      }), { once: true });
    })));
    return { pool: workerPool(ready), stop };
  } catch (error) {
    stop();
    throw error;
  }
}

async function makeShaders({ kit, image, archive, jobs, signal, report }) {
  const quiet = { print: () => {}, printErr: () => {} };
  const containers = await findShaders(await createBpe({ ...quiet }), (async function* files() {
    yield { path: 'default.xex', data: image };
    yield { path: '_startup.pac', data: archive };
  })());
  const count = Math.max(1, Math.min(jobs, 4));
  const glsl = await helpers('glsl_worker.js', count, signal);
  let shaders;
  try {
    shaders = await translateShaders(await createTranslator({ ...quiet }), await bytes('./py/shader_common.h'), containers,
      glslMaker(glsl.pool), (n, all) => report('shaders', 0.8 * (n / all)));
  } finally {
    glsl.stop();
  }
  if (shaders.length !== kit.info.shaders) throw new Error(`found ${shaders.length} of ${kit.info.shaders} shaders on the disc`);
  const uam = await helpers('uam_worker.js', count, signal);
  let made;
  try {
    made = await compileVariants(await text('./release/variants.txt'), shaders, uamCompile(uam.pool), (n, all) => report('shaders', 0.8 + 0.2 * (n / all)));
  } finally {
    uam.stop();
  }
  const pack = glslPackage(shaders);
  return tool(kit.llvm, [...kit.info.shader_args, '-I/svr2007/app/src/renut_engine/gpu/shaders', '-c', '/shaders/shaders.cpp', '-o', '/obj/game/shaders.o'], [
    ...kit.code, ['/shaders/glsl.bin', pack], ['/shaders/prepared.bin', made.file],
    ['/shaders/shaders.cpp', encode(shaderSource(shaders, pack.length, made.file.length))]], ['/obj/game/shaders.o'], signal);
}

/** xex, archive: default.xex and pac/_startup.pac. ready: generated code of an earlier run (tests). report(stage, fraction, text): 'translate', 'shaders', 'compile', 'link'. */
export async function buildNro({ xex, archive, kit, jobs, signal, report, ready }) {
  const { info } = kit;
  const decode = (d) => new TextDecoder().decode(d);
  report('translate', 0);
  const image = await programImage(xex, decode(kit.tree.get('app/config/image_view.txt')));
  const objects = new Map();

  const code = async () => {
    const config = [...kit.tree].filter(([p]) => /^app\/(config\/)?[^/]+$/.test(p)).map(([p, d]) => [`/${p}`, d]);
    config.push(['/app/generated/codegen.partition.json', kit.tree.get('tools/svr/release/partition.json')]);
    const raw = (await ask('codegen_worker.js', { image, files: config }, signal)).files;
    // the xex older than the image: the steps check it
    const files = [...kit.tree, ['app/assets/default.xex', xex], ['out/renut_image.bin', image]];
    const { files: generated } = await ask('post_worker.js', { files, generated: raw }, signal, ({ step }) => report('translate', Math.min(1, step / info.steps)));
    return new Map(generated.map(([p, d]) => [`/svr2007/app/generated/${p}`, d]));
  };
  const [generated] = await Promise.all([ready ?? code(), makeShaders({ kit, image, archive, jobs: Math.max(1, jobs - 1), signal, report })
    .then((made) => made.forEach((d, p) => objects.set(p, d)))]);

  report('compile', 0);
  const headers = [...kit.code, ...[...generated].filter(([p]) => !p.endsWith('.cpp'))];
  const units = Object.entries(info.units).map(([path, kind]) => {
    const file = `/svr2007/${path}`;
    const data = generated.get(file) ?? kit.code.get(file);
    if (!data) throw new Error(`${path} was not generated`);
    return { file, kind, data, weight: data.length, object: `/obj/game/${path.split('/').pop()}.o` };
  });
  await lanes(units, jobs, async ({ file, kind, data, object }) => {
    const out = await tool(kit.llvm, [...info.kinds[kind], '-c', file, '-o', object], [...headers, [file, data]], [object], signal);
    objects.set(object, out.get(object));
  }, (done, total) => report('compile', done / total, `${done} of ${total}`));

  report('link', 0);
  const linked = await tool(kit.llvm, info.link, [...kit.link, ...objects], ['/game.elf'], signal);
  const nro = elfToNro(linked.get('/game.elf'), kit.link.get('/icon.jpg'), kit.link.get('/game.nacp'));
  report('link', 1);
  return { nro, elf: linked.get('/game.elf'), generated, objects };
}
