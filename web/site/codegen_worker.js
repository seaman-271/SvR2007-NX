// SPDX-License-Identifier: GPL-3.0-or-later
// The code generator (wasm/codegen, web/codegen/): the game's program to C++. { image, files } -> { files }.
import createCodegen from './wasm/codegen.mjs';

self.onmessage = async ({ data: { image, files } }) => {
  try {
    const lines = [];
    const m = await createCodegen({ print: () => {}, printErr: (line) => lines.push(line) });
    const put = (path, data) => {
      m.FS.mkdirTree(path.slice(0, path.lastIndexOf('/')));
      m.FS.writeFile(path, data);
    };
    for (const [path, data] of files) put(path, data);
    put('/image.bin', image);
    put('/app/assets/default.xex', new Uint8Array(1));
    const code = m.callMain(['/app/renut_manifest.toml', '/image.bin', '/app/config/image_view.txt']);
    if (code) throw new Error(`the code generator stopped (${code})\n${lines.slice(-20).join('\n')}`);
    const out = m.FS.readdir('/app/generated').filter((f) => f[0] !== '.').map((f) => [f, m.FS.readFile(`/app/generated/${f}`)]);
    self.postMessage({ files: out }, out.map(([, d]) => d.buffer));
  } catch (error) {
    self.postMessage({ error: String(error?.message ?? error) });
  }
};
