// SPDX-License-Identifier: GPL-3.0-or-later
// The game's shaders, made from the player's disc, as two source files that the last step compiles into the program.
// After nfsmw-nx-installer's lib/game_shaders.js and lib/variants.js (StevensND) and renut_nx_ultimate_installer
// (ChanseyIsTheBest), GPL-3.0:
//   1. wasm/bpe_shaders: the shader containers in the game's archives, also inside their compressed blocks;
//   2. wasm/renut_hlsl: the Xbox 360 microcode to HLSL, and the numbers of the program's shader table;
//   3. lib/glsl_job.js on several workers: early alpha, DXC, SPIRV-Cross and the GLSL passes;
//   4. wasm/uam on several workers: the variants of release/variants.txt compiled for the Switch.
import { boolMask, parseNumbers, zstdRawFrame } from './glsl_package.js';

const CACHE_TAG = 'uam110-sw8-bnx7\0'; // kCacheTag of banjo_renut_deko3d.cpp
const encoder = new TextEncoder();

/** files: async iterable of Uint8Array. Returns the distinct containers. */
export async function findShaders(bpe, files, onFile = () => {}) {
  let count = 0;
  for await (const { path, data } of files) {
    const at = bpe._malloc(data.length);
    if (!at) throw new Error('not enough memory to read the game archives');
    bpe.HEAPU8.set(data, at);
    count += bpe._scan(at, data.length);
    bpe._free(at);
    onFile(path, count);
  }
  const size = bpe._malloc(4);
  const out = [];
  for (let i = 0; i < count; i++) {
    const p = bpe._get(i, size);
    out.push(bpe.HEAPU8.slice(p, p + bpe.HEAPU32[size >> 2]));
  }
  return out;
}

/** containers -> [{ name, glsl, numbers }], sorted by hash. glsl(name, hlsl) runs on a worker. */
export async function translateShaders(tr, common, containers, glsl, onShader = () => {}) {
  tr.FS.writeFile('/shader_common.h', common);
  tr.FS.mkdir('/in');
  containers.forEach((bytes, i) => tr.FS.writeFile(`/in/${i}.bin`, bytes));
  tr.callMain(['/in', '/out', '/shader_common.h']);
  const names = tr.FS.readdir('/out').filter((f) => f.endsWith('.hlsl')).map((f) => f.slice(0, -5));
  let done = 0;
  const shaders = await Promise.all(names.map(async (name) => {
    const text = new TextDecoder().decode(await glsl(name, tr.FS.readFile(`/out/${name}.hlsl`, { encoding: 'utf8' })));
    onShader(++done, names.length);
    return { name, glsl: text, numbers: parseNumbers(tr.FS.readFile(`/out/${name}.txt`, { encoding: 'utf8' })) };
  }));
  return shaders.sort((a, b) => (a.numbers.hash < b.numbers.hash ? -1 : 1));
}

function fnv1a64(bytes) {
  let hi = 0xcbf29ce4;
  let lo = 0x84222325;
  for (let i = 0; i < bytes.length; i++) {
    lo = (lo ^ bytes[i]) >>> 0;
    const p = lo * 0x1b3; // < 2^41: exact
    hi = (Math.imul(hi, 0x1b3) + Math.floor(p / 4294967296) + (lo << 8)) >>> 0;
    lo = p >>> 0;
  }
  return (BigInt(hi) << 32n) | BigInt(lo);
}

function variantText(glsl, pairs) {
  const body = glsl.indexOf('\n') + 1;
  return glsl.slice(0, body) + pairs.map((p) => `#define SPIRV_CROSS_CONSTANT_ID_${p.replace('=', ' ')}u\n`).join('') + glsl.slice(body);
}

/** The variants of `list` ("<vs|ps>_<HASH> <id>=<value>,..." lines) compiled for the Switch: a "BDKC" cache, version 1. */
export async function compileVariants(list, shaders, compile, onVariant = () => {}) {
  const sources = new Map(shaders.map((s) => [s.name, s.glsl]));
  const jobs = list.split('\n').filter((l) => l.trim()).map((line) => {
    const [name, rest = ''] = line.trim().split(' ');
    return { name, text: variantText(sources.get(name) ?? '\n', rest ? rest.split(',') : []) };
  }).filter((j) => sources.has(j.name));
  const cache = new Map();
  let done = 0;
  await Promise.all(jobs.map(async ({ name, text }) => {
    const { dksh } = await compile(name.startsWith('ps_') ? 4 : 0, text);
    if (dksh) cache.set(fnv1a64(encoder.encode(text)), dksh);
    onVariant(++done, jobs.length);
  }));
  const keys = [...cache.keys()].sort((a, b) => (a < b ? -1 : 1));
  const out = new Uint8Array(keys.reduce((sum, key) => sum + 12 + cache.get(key).length, 24));
  const view = new DataView(out.buffer);
  out.set(encoder.encode('BDKC'));
  view.setUint32(4, 1, true);
  out.set(encoder.encode(CACHE_TAG), 8);
  let at = 24;
  for (const key of keys) {
    const code = cache.get(key);
    view.setBigUint64(at, key, true);
    view.setUint32(at + 8, code.length, true);
    out.set(code, at + 12);
    at += 12 + code.length;
  }
  return { file: out, count: keys.length, total: jobs.length };
}

/** The GLSL package, version 1 without a dictionary (tools/deko3d_shader_package.py --raw). */
export function glslPackage(shaders) {
  const entries = shaders.map(({ name, glsl, numbers }) => {
    const text = encoder.encode(glsl);
    return { hash: numbers.hash, stage: name.startsWith('ps_') ? 4 : 0, size: text.length, frame: zstdRawFrame(text), mask: boolMask(glsl) };
  });
  const dataAt = 32 + 56 * entries.length;
  let size = 0;
  for (const e of entries) {
    e.at = size;
    size += (e.frame.length + 7) & ~7;
  }
  const out = new Uint8Array(dataAt + size);
  const view = new DataView(out.buffer);
  out.set(encoder.encode('BDKG'));
  [1, entries.length, 0, 32, dataAt, 0, 0].forEach((v, i) => view.setUint32(4 + 4 * i, v, true));
  entries.forEach((e, i) => {
    const at = 32 + 56 * i;
    view.setBigUint64(at, e.hash, true);
    [e.at, e.frame.length, e.size, e.stage, ...e.mask].forEach((v, k) => view.setUint32(at + 8 + 4 * k, v, true));
    out.set(e.frame, dataAt + e.at);
  });
  return out;
}

/** The program's shader table (shader_cache.h), with the package and the compiled variants beside it. */
export function shaderSource(shaders, packageSize, preparedSize) {
  const inputs = [];
  const literals = [];
  const entries = shaders.map(({ numbers: n }) => {
    const line = [`0x${n.hash.toString(16)}ull`, 0, 0, 0, 0, n.specConstantsMask, n.vertexFetchMemoryMask, n.textureFetchMask,
      `{${n.memExportConstants}}`, `{${n.floatConstants}}`, inputs.length, n.vertexInputs.length, literals.length, n.literals.length, n.shaderFlags];
    inputs.push(...n.vertexInputs.map((v) => `{${v}}`));
    literals.push(...n.literals.map(([reg, ...value]) => `{${reg},{${value}}}`));
    return `{${line}}`;
  });
  const blob = (section, name, file) => `__asm__(".section .rodata.${section},\\"a\\"\\n.global ${name}\\n.type ${name}, %object\\n.balign 16\\n`
    + `${name}:\\n.incbin \\"${file}\\"\\n.size ${name}, .-${name}\\n.previous\\n");\n`;
  return `#include "shader_cache.h"
ShaderCacheEntry g_shaderCacheEntries[] = {${entries.join(',\n')}};
ShaderVertexInput g_shaderVertexInputs[] = {${inputs.join(',')}${inputs.length ? ',' : ''}{0,0,0,0,0,0,0}};
ShaderLiteral g_shaderLiterals[] = {${literals.join(',')}${literals.length ? ',' : ''}{0,{0,0,0,0}}};
const uint8_t g_compressedSpirvCache[] = {0};
const size_t g_spirvCacheCompressedSize = 0;
const size_t g_spirvCacheDecompressedSize = 0;
const size_t g_shaderCacheEntryCount = ${shaders.length};
extern const uint32_t g_shaderCacheLayout = 7;
${blob('banjo_deko3d_glsl', 'g_deko3dGlslPackage', '/shaders/glsl.bin')}extern const size_t g_deko3dGlslPackageSize = ${packageSize};
${blob('svr_prepared', 'g_svrPreparedShaders', '/shaders/prepared.bin')}extern const size_t g_svrPreparedShadersSize = ${preparedSize};
`;
}
