// SPDX-License-Identifier: GPL-3.0-or-later
// One uam, the Switch's shader compiler (lib/uam.js); after nfsmw-nx-installer's uam_worker.js.
import createUam from './wasm/uam.mjs';
import { loadUam } from './lib/uam.js';

const uam = await loadUam(createUam, { print: () => {}, printErr: () => {} });
self.onmessage = ({ data: { id, stage, text } }) => {
  let reply;
  try {
    reply = uam.compile(stage, text);
  } catch (error) {
    reply = { error: error.message || String(error) };
  }
  self.postMessage({ id, ...reply }, reply.dksh ? [reply.dksh.buffer] : []);
};
self.postMessage({ ready: true });
