// SPDX-License-Identifier: GPL-3.0-or-later
// The page's own files, by their path from the page's folder.
const root = new URL('../', import.meta.url);

export async function bytes(path) {
  const response = await fetch(new URL(path, root));
  if (!response.ok) throw new Error(`could not download ${path} (${response.status})`);
  return new Uint8Array(await response.arrayBuffer());
}
export const text = async (path) => new TextDecoder().decode(await bytes(path));
// Pyodide in Node wants a path, on the page an address
export const folder = (path) => {
  const url = new URL(path, root);
  return url.protocol === 'file:' ? decodeURIComponent(url.pathname) : url.href;
};
