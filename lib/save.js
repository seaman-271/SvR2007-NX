// SPDX-License-Identifier: GPL-3.0-or-later
// The finished port with the game's files: to the SD card, or as a zip through sw.js (after nfsmw-nx-installer).
import { ZipWriter, zipSize } from './zip.js';

export const FOLDER = ['switch', 'svr2007-nx'];
const CHUNK = 8 * 1024 * 1024;

/** The disc's files that the game reads: all but the console's own update. */
export const gameFiles = (files) => files.filter((f) => !f.path.startsWith('$'));

async function* chunksOf(file) {
  for (let at = 0; at < file.size; at += CHUNK) yield file.read(at, Math.min(CHUNK, file.size - at));
}
const memoryFile = (path, data) => ({ path, size: data.length, read: async (at, n) => data.subarray(at, at + n) });
const list = ({ nro, toml, files }) => [memoryFile('svr2007-nx.nro', nro), memoryFile('svr2007.toml', toml),
  ...gameFiles(files).map((f) => ({ ...f, path: `game_root/${f.path}` }))];

export async function writeZip(parts, sink, onProgress) {
  const all = list(parts).map((f) => ({ ...f, path: `${FOLDER.join('/')}/${f.path}` }));
  const size = zipSize(all);
  let done = 0;
  const zip = new ZipWriter({ write: async (data) => { await sink.write(data); onProgress((done += data.length) / size); }, close: () => sink.close?.() });
  for (const f of all) await zip.addFile(f.path, f.size, chunksOf(f));
  await zip.finish();
  return size;
}
export const sizeOfZip = (parts) => zipSize(list(parts).map((f) => ({ ...f, path: `${FOLDER.join('/')}/${f.path}` })));

export async function downloadZip(parts, name, onProgress) {
  const registration = await navigator.serviceWorker.register('./sw.js');
  await navigator.serviceWorker.ready;
  const worker = registration.active;
  const id = crypto.randomUUID();
  const data = new MessageChannel();
  const ack = new MessageChannel();
  let credits = 0;
  let cancelled = false;
  let wake = () => {};
  data.port1.onmessage = ({ data: m }) => {
    if (m === 'pull') credits++;
    else cancelled = true;
    wake();
  };
  const ready = new Promise((resolve) => (ack.port1.onmessage = resolve));
  worker.postMessage({ type: 'download', id, size: sizeOfZip(parts), name }, [data.port2, ack.port2]);
  await ready;
  const frame = document.createElement('iframe');
  frame.hidden = true;
  frame.src = `./download/${id}/${name}`;
  document.body.append(frame);
  const alive = setInterval(() => worker.postMessage({ type: 'ping' }), 10000);
  try {
    await writeZip(parts, {
      async write(bytes) {
        while (!credits && !cancelled) await new Promise((resolve) => (wake = resolve));
        if (cancelled) throw new DOMException('cancelled', 'AbortError');
        credits--;
        const { buffer } = bytes.slice();
        data.port1.postMessage({ chunk: buffer }, [buffer]);
      },
    }, onProgress);
    data.port1.postMessage({ end: true });
  } catch (error) {
    data.port1.postMessage({ error: error.message });
    throw error;
  } finally {
    clearInterval(alive);
  }
}

/** Writes to the card. Files of the game that are already there with the right size stay, and so does svr2007.toml. */
export async function writeCard(card, parts, onProgress) {
  const path = FOLDER.slice(FOLDER.indexOf(card.name) + 1); // someone may pick switch or switch/svr2007-nx instead
  let folder = card;
  for (const name of path) folder = await folder.getDirectoryHandle(name, { create: true });
  const all = list(parts);
  const total = all.reduce((sum, f) => sum + f.size, 0);
  let done = 0;
  for (const f of all) {
    const names = f.path.split('/');
    const last = names.pop();
    let dir = folder;
    for (const name of names) dir = await dir.getDirectoryHandle(name, { create: true });
    const old = await dir.getFileHandle(last).then((h) => h.getFile()).catch(() => null);
    if (old && last !== 'svr2007-nx.nro' && (last === 'svr2007.toml' || old.size === f.size)) {
      done += f.size;
      continue;
    }
    const out = await (await dir.getFileHandle(last, { create: true })).createWritable();
    try {
      for await (const chunk of chunksOf(f)) {
        await out.write(chunk);
        onProgress((done += chunk.length) / total, f.path);
      }
      await out.close();
    } catch (error) {
      await out.abort().catch(() => {});
      throw error;
    }
  }
  return [card.name, ...path].join('/');
}
