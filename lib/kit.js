// SPDX-License-Identifier: GPL-3.0-or-later
// Downloads the kit (web/tools/build_kit.py): Clang and LLD as WebAssembly, the port's own compiled parts, headers and the Python
// steps. Nothing of the game is in it. Checked by SHA-256 and kept in the browser's cache. After PathofRadiance-NX's lib/kit.js.
import { bytes, text } from './fetch.js';

const CACHE = 'svr2007-kit';
export const hex = async (data) => [...new Uint8Array(await crypto.subtle.digest('SHA-256', data))].map((b) => b.toString(16).padStart(2, '0')).join('');

function unpack(data) {
  const size = new DataView(data.buffer, data.byteOffset).getUint32(0, true);
  const files = new Map();
  let at = 4 + size;
  for (const [name, length] of JSON.parse(new TextDecoder().decode(data.subarray(4, 4 + size)))) {
    files.set(name, data.slice(at, at + length));
    at += length;
  }
  return files;
}

export async function gunzip(data) {
  return new Uint8Array(await new Response(new Blob([data]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer());
}

export const loadManifest = async () => JSON.parse(await text('./kit/kit.json'));

export async function loadKit(info, onProgress = () => {}) {
  const parts = Object.entries(info.files);
  const total = parts.reduce((sum, [, f]) => sum + f.size, 0);
  const cache = await globalThis.caches?.open(CACHE).catch(() => null);
  let done = 0;
  const load = async ({ file, size, sha256 }) => {
    const key = `https://kit.invalid/${file}`;
    const kept = await cache?.match(key).catch(() => null);
    const data = kept ? new Uint8Array(await kept.arrayBuffer()) : await bytes(`./kit/${file}`);
    if ((await hex(data)) !== sha256) {
      await cache?.delete(key).catch(() => {});
      throw new Error(`${file} arrived damaged. Try again.`);
    }
    if (!kept) await cache?.put(key, new Response(data)).catch(() => {}); // a full disk only costs the cache
    onProgress((done += size) / total);
    return gunzip(data);
  };
  const kit = { info };
  await Promise.all(parts.map(async ([name, f]) => {
    const data = await load(f);
    kit[name] = name === 'llvm' ? await WebAssembly.compile(data) : unpack(data);
  }));
  for (const request of (await cache?.keys().catch(() => null)) ?? []) {
    if (!parts.some(([, f]) => request.url.endsWith(`/${f.file}`))) await cache.delete(request);
  }
  return kit;
}
