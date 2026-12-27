// The page's image of default.xex against the native generator's: node web/test/image_node.mjs XEX IMAGE
import './node_page.mjs';
import fs from 'node:fs';
import { programImage } from '../site/lib/build.js';
const image = await programImage(new Uint8Array(fs.readFileSync(process.argv[2])), fs.readFileSync(new URL('../../app/config/image_view.txt', import.meta.url), 'utf8'));
console.log(image.length, Buffer.compare(Buffer.from(image), fs.readFileSync(process.argv[3])) ? 'DIFFERENT' : 'same image');
