#!/usr/bin/env python3
"""The page on http://127.0.0.1:8193/ for tests. With a disc image as argument, /test.iso serves its pieces, so a test can
choose it without a file dialog: (await import('./app.js')).choose(await testDisc()), testDisc from /test.js."""
import functools, http.server, os, re, sys
ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'site'); ISO = sys.argv[1] if len(sys.argv) > 1 else None
JS = b"""export async function testDisc() {
  const size = Number((await fetch('/test.iso', { method: 'HEAD' })).headers.get('X-Size'));
  return { name: 'test.iso', size, slice: (a, b) => ({ arrayBuffer: async () => (await fetch('/test.iso', { headers: { Range: `bytes=${a}-${Math.min(b, size) - 1}` } })).arrayBuffer() }) };
}"""
class H(http.server.SimpleHTTPRequestHandler):
    extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map, '.mjs': 'text/javascript', '.js': 'text/javascript', '.wasm': 'application/wasm'}
    def end_headers(self): self.send_header('Cache-Control', 'no-store'); super().end_headers()
    def log_message(self, *a): pass
    def send(self, data, kind, code=200):
        self.send_response(code); self.send_header('Content-Type', kind); self.send_header('Content-Length', str(len(data))); self.end_headers(); self.wfile.write(data)
    def do_HEAD(self):
        if self.path == '/test.iso' and ISO:
            self.send_response(200); self.send_header('X-Size', str(os.path.getsize(ISO))); self.end_headers()
        else: super().do_HEAD()
    def do_GET(self):
        if self.path == '/test.js': return self.send(JS, 'text/javascript')
        m = re.fullmatch(r'bytes=(\d+)-(\d+)', self.headers.get('Range', ''))
        if self.path == '/test.iso' and ISO and m:
            with open(ISO, 'rb') as f: f.seek(int(m[1])); return self.send(f.read(int(m[2]) - int(m[1]) + 1), 'application/octet-stream', 206)
        super().do_GET()
http.server.ThreadingHTTPServer(('127.0.0.1', 8193), functools.partial(H, directory=ROOT)).serve_forever()
