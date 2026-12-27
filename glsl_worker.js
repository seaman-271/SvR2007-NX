// SPDX-License-Identifier: GPL-3.0-or-later
// One GLSL worker (lib/glsl_job.js); after nfsmw-nx-installer's glsl_worker.js. worker.js runs several (lib/pool.js).
import createDxc from './wasm/dxc_web.mjs';
import createSpirvCross from './wasm/spirv_cross.mjs';
import { loadPyodide } from './vendor/pyodide/pyodide.mjs';
import { glslJob } from './lib/glsl_job.js';
import { folder, text } from './lib/fetch.js';

const handle = await glslJob({
  createDxc, createSpirvCross, loadPyodide,
  pyodideIndex: folder('./vendor/pyodide/'),
  readPy: (name) => text(`./py/${name}`),
});
self.onmessage = ({ data }) => {
  const reply = handle(data);
  self.postMessage(reply, reply.glsl ? [reply.glsl.buffer] : []);
};
self.postMessage({ ready: true });
