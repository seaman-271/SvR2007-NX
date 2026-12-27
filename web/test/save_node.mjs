// The page's zip and SD card folder in Node: node web/test/save_node.mjs ISO NRO OUT_DIR
import './node_page.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { listIsoFiles } from '../site/lib/iso.js';
import { writeCard, writeZip } from '../site/lib/save.js';
const [,, iso, nro, out] = process.argv; fs.mkdirSync(out + '/card', { recursive: true });
const parts = { nro: new Uint8Array(fs.readFileSync(nro)), toml: new Uint8Array(fs.readFileSync(new URL('../../app/svr2007_switch.toml', import.meta.url))), files: await listIsoFiles(await fs.openAsBlob(iso)) };
const fd = fs.openSync(out + '/svr2007-nx.zip', 'w'); let n = 0;
// a folder handle like the browser's
const handle = (dir, name) => ({
  name,
  getDirectoryHandle: async (d, o) => { const p = path.join(dir, d); if (o?.create) fs.mkdirSync(p, { recursive: true }); else fs.statSync(p); return handle(p, d); },
  getFileHandle: async (f, o) => {
    const p = path.join(dir, f); if (!o?.create) fs.statSync(p);
    return { getFile: async () => ({ size: fs.statSync(p).size }), createWritable: async () => { const w = fs.openSync(p + '.part', 'w'); return { write: async (b) => { fs.writeSync(w, b); }, close: async () => { fs.closeSync(w); fs.renameSync(p + '.part', p); }, abort: async () => fs.closeSync(w) }; } };
  },
});
await Promise.all([
  writeZip(parts, { write: async (b) => { n += b.length; fs.writeSync(fd, b); } }, () => {}).then((size) => { fs.closeSync(fd); console.log('zip', n, 'announced', size); }),
  writeCard(handle(out + '/card', 'card'), parts, () => {}).then((to) => console.log('card', to)),
]);
