// SPDX-License-Identifier: GPL-3.0-or-later
// Runs the page's modules in Node: Web Workers over worker_threads and fetch() of local files.
import fs from 'node:fs';
import { Worker as Thread, isMainThread, parentPort, workerData } from 'node:worker_threads';
import { fileURLToPath } from 'node:url';

const realFetch = globalThis.fetch;
globalThis.fetch = async (url, options) => {
  const u = new URL(url);
  return u.protocol === 'file:' ? new Response(fs.readFileSync(fileURLToPath(u))) : realFetch(url, options);
};
globalThis.Worker = class {
  constructor(url) {
    this.listeners = [];
    this.thread = new Thread(new URL(import.meta.url), { workerData: { url: String(url) }, resourceLimits: { maxOldGenerationSizeMb: 8000 } });
    this.thread.on('message', (data) => {
      this.onmessage?.({ data });
      for (const l of [...this.listeners]) {
        if (l.once) this.listeners.splice(this.listeners.indexOf(l), 1);
        l.f({ data });
      }
    });
    this.thread.on('error', (error) => (this.onerror ? this.onerror({ message: String(error?.stack ?? error) }) : console.error(error)));
  }
  addEventListener(type, f, { once = false } = {}) { if (type === 'message') this.listeners.push({ f, once }); }
  postMessage(message, transfer) { this.thread.postMessage(message, transfer); }
  terminate() { this.thread.terminate(); }
};
if (!isMainThread && workerData?.url) {
  globalThis.self = globalThis;
  const waiting = [];
  globalThis.postMessage = (m, t) => parentPort.postMessage(m, t);
  parentPort.on('message', (data) => (globalThis.onmessage ? globalThis.onmessage({ data }) : waiting.push(data)));
  await import(workerData.url);
  for (const data of waiting) globalThis.onmessage({ data });
}
