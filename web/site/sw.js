// SPDX-License-Identifier: GPL-3.0-or-later
// Serves the zip that the page makes as an ordinary download, one piece at a time, so it never has to fit in memory.
// After nfsmw-nx-installer's sw.js (StevensND).
const jobs = new Map();

self.addEventListener('install', () => self.skipWaiting());
self.addEventListener('activate', (event) => event.waitUntil(self.clients.claim()));
self.addEventListener('message', ({ data, ports }) => {
  if (data?.type !== 'download') return; // "ping" only keeps this worker alive during a download
  jobs.set(data.id, { port: ports[0], size: data.size, name: data.name });
  ports[1].postMessage('ready');
});
self.addEventListener('fetch', (event) => {
  const id = /\/download\/([\w-]+)\//.exec(new URL(event.request.url).pathname)?.[1];
  const job = jobs.get(id);
  if (!job) return;
  jobs.delete(id);
  const stream = new ReadableStream({
    start(controller) {
      job.port.onmessage = ({ data }) => {
        if (data.chunk) controller.enqueue(new Uint8Array(data.chunk));
        else if (data.end) controller.close();
        else controller.error(new Error(data.error));
      };
    },
    pull: () => job.port.postMessage('pull'),
    cancel: () => job.port.postMessage('cancel'),
  }, { highWaterMark: 4 });
  event.respondWith(new Response(stream, {
    headers: { 'Content-Type': 'application/zip', 'Content-Disposition': `attachment; filename="${job.name}"`, 'Content-Length': String(job.size) },
  }));
});
