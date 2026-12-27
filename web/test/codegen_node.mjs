// The page's code generator alone: node web/test/codegen_node.mjs IMAGE OUT_DIR
import './node_page.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { loadKit, loadManifest } from '../site/lib/kit.js';
const [,, image, out] = process.argv; const kit = await loadKit(await loadManifest());
const files = [...kit.tree].filter(([p]) => /^app\/(config\/)?[^/]+$/.test(p)).map(([p, d]) => [`/${p}`, d]);
files.push(['/app/generated/codegen.partition.json', kit.tree.get('tools/svr/release/partition.json')]);
const w = new Worker(new URL('../site/codegen_worker.js', import.meta.url), { type: 'module' });
w.onmessage = ({ data }) => {
  if (data.error) { console.log('FAIL', data.error); process.exit(1); }
  if (!data.files) return;
  for (const [n, d] of data.files) { fs.mkdirSync(path.dirname(`${out}/${n}`), { recursive: true }); fs.writeFileSync(`${out}/${n}`, d); }
  console.log(data.files.length, 'files'); process.exit(0);
};
w.postMessage({ image: new Uint8Array(fs.readFileSync(image)), files });
