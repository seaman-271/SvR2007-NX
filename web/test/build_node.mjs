// The page's whole build in Node: node web/test/build_node.mjs ISO OUT_DIR [JOBS [GENERATED]] (GENERATED: generated code to start from)
import './node_page.mjs';
import fs from 'node:fs';
import { buildNro } from '../site/lib/build.js';
import { listIsoFiles } from '../site/lib/iso.js';
import { hex, loadKit, loadManifest } from '../site/lib/kit.js';
const [,, iso, out, jobs = '6', from] = process.argv; const t0 = Date.now(); const say = (...a) => console.log(((Date.now() - t0) / 1000).toFixed(0), ...a);
const files = await listIsoFiles(await fs.openAsBlob(iso)); const info = await loadManifest();
const get = (p) => { const f = files.find((x) => x.path.toLowerCase() === p); return f.read(0, f.size); };
const xex = await get('default.xex'); if ((await hex(xex)) !== info.xex_sha256) throw new Error('another disc');
const kit = await loadKit(info); say('kit', files.length, 'files on the disc'); let last = '';
const walk = (d, r = '') => fs.readdirSync(d + r, { withFileTypes: true }).flatMap((e) => (e.isDirectory() ? walk(d, `${r}/${e.name}`) : [`${r}/${e.name}`]));
const ready = from && new Map(walk(from).filter((f) => /\.(h|cpp|inc)$/.test(f)).map((f) => [`/svr2007/app/generated${f}`, new Uint8Array(fs.readFileSync(from + f))]));
const r = await buildNro({ ready, xex, archive: await get('pac/_startup.pac'), kit, jobs: Number(jobs), report: (stage, f, text = '') => { const s = `${stage} ${Math.floor(f * 10) * 10}%`; if (s !== last) say(s, text); last = s; } });
fs.mkdirSync(out + '/generated/hot', { recursive: true }); fs.mkdirSync(out + '/obj', { recursive: true });
fs.writeFileSync(out + '/svr2007-nx.nro', r.nro); fs.writeFileSync(out + '/game.elf', r.elf);
for (const [p, d] of r.generated) fs.writeFileSync(out + '/generated/' + p.slice('/svr2007/app/generated/'.length), d);
for (const [p, d] of r.objects) fs.writeFileSync(out + '/obj/' + p.split('/').pop(), d);
say('done', r.nro.length); process.exit(0);
