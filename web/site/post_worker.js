// SPDX-License-Identifier: GPL-3.0-or-later
// The Python steps over the generated code (tools/post_codegen.py, unchanged) in Pyodide. { files, generated, ready } -> { files }.
import { loadPyodide } from './vendor/pyodide/pyodide.mjs';
import { folder, text } from './lib/fetch.js';

const ROOT = '/svr2007';
self.onmessage = async ({ data: { files, generated } }) => {
  const lines = [];
  try {
    const line = (s) => {
      lines.push(s);
      if (lines.length > 60) lines.shift();
      const step = /^post_codegen: step #(\d+) (\S+)/.exec(s);
      if (step) self.postMessage({ step: Number(step[1]), name: step[2] });
    };
    const py = await loadPyodide({ indexURL: folder('./vendor/pyodide/'), stdout: line, stderr: line });
    const put = (path, data) => {
      py.FS.mkdirTree(path.slice(0, path.lastIndexOf('/')));
      py.FS.writeFile(path, data);
    };
    for (const [path, data] of files) put(`${ROOT}/${path}`, data);
    for (const [name, data] of generated) put(`${ROOT}/app/generated/${name}`, data);
    py.runPython(await text('./post_driver.py'));
    const code = py.globals.get('post')();
    if (code) throw new Error(`a step over the generated code stopped (${code})\n${lines.join('\n')}`);
    const out = [];
    const walk = (dir, prefix) => {
      for (const name of py.FS.readdir(dir)) {
        if (name[0] === '.') continue;
        const path = `${dir}/${name}`;
        if (py.FS.isDir(py.FS.stat(path).mode)) walk(path, `${prefix}${name}/`);
        else if (/\.(h|cpp|inc)$/.test(name)) out.push([prefix + name, py.FS.readFile(path)]);
      }
    };
    walk(`${ROOT}/app/generated`, '');
    self.postMessage({ files: out }, out.map(([, d]) => d.buffer));
  } catch (error) {
    self.postMessage({ error: `${error?.message ?? error}\n${lines.join('\n')}` });
  }
};
