// SPDX-License-Identifier: GPL-3.0-or-later
import { buildNro, Cancelled } from './lib/build.js';
import { listIsoFiles } from './lib/iso.js';
import { hex, loadKit, loadManifest } from './lib/kit.js';
import { downloadZip, gameFiles, writeCard } from './lib/save.js';

const $ = (id) => document.getElementById(id);
const STAGES = ['kit', 'translate', 'shaders', 'compile', 'link'];
const state = { files: null, xex: null, manifest: null, kit: null, nro: null, abort: null, busy: false, at: {} };
const clock = (ms) => `${Math.floor(ms / 60000)}:${String(Math.floor(ms / 1000) % 60).padStart(2, '0')}`;
const find = (files, path) => files.find((f) => f.path.toLowerCase() === path);

function update() {
  const { files, manifest, nro, abort, busy } = state;
  $('iso').disabled = busy;
  $('build').disabled = busy || !files || !manifest;
  $('cancel').hidden = !abort;
  $('jobs').disabled = busy;
  for (const id of ['saveCard', 'saveZip', 'saveNro']) $(id).disabled = busy || !nro || !files;
}

// ---- disc ----
export async function choose(file) {
  if (!file || state.busy) return;
  Object.assign(state, { files: null, xex: null, nro: null });
  const say = (text, kind = '') => Object.assign($('discState'), { textContent: text, className: kind });
  say(`Checking ${file.name} ...`);
  update();
  try {
    const files = await listIsoFiles(file);
    await state.loading; // a file can be chosen before kit.json is here
    const program = find(files, 'default.xex');
    const xex = program && (await program.read(0, program.size));
    if (!xex || (await hex(xex)) !== state.manifest.xex_sha256 || !find(files, 'pac/_startup.pac')) {
      say(`${file.name} is a different game or version. The port needs WWE SmackDown vs. Raw 2007 (USA, Europe) for the Xbox 360.`, 'bad');
    } else {
      Object.assign(state, { files, xex });
      $('gameSize').textContent = `${(gameFiles(files).reduce((sum, f) => sum + f.size, 6e7) / 1e9).toFixed(1)} GB`;
      say(`${file.name}: this is the right disc.`, 'good');
    }
  } catch (error) {
    say(`Could not read ${file.name}: ${error.message}`, 'bad');
  }
  update();
}
$('iso').addEventListener('change', (event) => {
  choose(event.target.files[0]);
  event.target.value = ''; // so that the same file can be chosen again
});
for (const type of ['dragenter', 'dragover', 'dragleave', 'drop']) {
  $('drop').addEventListener(type, (event) => {
    event.preventDefault();
    $('drop').classList.toggle('over', type === 'dragenter' || type === 'dragover');
    if (type === 'drop') choose(event.dataTransfer.files[0]);
  });
}

// ---- build ----
function show(stage, fraction = 0, text = '') {
  state.at[stage] = fraction;
  if (stage === 'compile') state.at.translate = state.at.shaders = 1;
  if (stage === 'link') state.at.compile = 1;
  for (const li of document.querySelectorAll('#stages li')) {
    const f = state.at[li.dataset.stage];
    li.className = f >= 1 ? 'done' : f === undefined ? '' : 'now';
  }
  // the tiles: the Python steps while they run (the shaders end before them), then the files
  if (stage === 'shaders') return;
  const [done, total] = /^(\d+) of (\d+)$/.exec(text)?.slice(1).map(Number) ?? [Math.floor(fraction * 60), 60];
  const map = $('map');
  while (map.children.length > total) map.lastChild.remove();
  while (map.children.length < total) map.append(document.createElement('i'));
  const busy = text.includes(' of ') ? Number($('jobs').value) : 1;
  [...map.children].forEach((tile, i) => (tile.className = i < done ? 'done' : i < done + busy ? 'busy' : ''));
  state.progress = text || (fraction < 1 && fraction > 0 ? `${Math.round(fraction * 100)} %` : '');
}

$('build').addEventListener('click', async () => {
  const abort = new AbortController();
  Object.assign(state, { abort, busy: true, nro: null, at: {}, progress: '' });
  $('failure').hidden = true;
  $('progress').hidden = false;
  $('saveState').textContent = '';
  update();
  const started = Date.now();
  const timer = setInterval(() => {
    $('status').textContent = [state.progress, clock(Date.now() - started)].filter(Boolean).join(', ');
  }, 1000);
  const wake = await navigator.wakeLock?.request('screen').catch(() => null);
  try {
    show('kit');
    state.kit ??= await loadKit(state.manifest, (f) => show('kit', f));
    show('kit', 1);
    if (abort.signal.aborted) throw new Cancelled();
    const pac = find(state.files, 'pac/_startup.pac');
    const { nro } = await buildNro({
      xex: state.xex, archive: await pac.read(0, pac.size), kit: state.kit, jobs: Number($('jobs').value), signal: abort.signal, report: show,
    });
    state.nro = nro;
    document.querySelectorAll('#map i').forEach((tile) => (tile.className = 'done'));
    clearInterval(timer);
    $('status').textContent = `Done in ${clock(Date.now() - started)}. Now save it below.`;
  } catch (error) {
    if (abort.signal.aborted || error instanceof Cancelled) {
      $('progress').hidden = true;
    } else {
      console.error(error);
      $('status').textContent = '';
      $('failureText').textContent = error.crash
        ? 'A build step crashed, most likely because it ran out of memory. Close other tabs and programs, choose fewer parallel jobs and build again.'
        : !state.kit ? 'Could not get the build tools. Check your connection and build again.'
          : 'The build failed. Please open an issue on GitHub with the details below.';
      $('failureLog').textContent = `${error.message}\n${navigator.userAgent}`;
      $('failure').hidden = false;
      document.querySelectorAll('#map i.busy').forEach((tile) => (tile.className = ''));
    }
    abort.abort(); // stops what is still running beside the step that failed
  } finally {
    clearInterval(timer);
    wake?.release();
    Object.assign(state, { abort: null, busy: false });
    update();
  }
});
$('cancel').addEventListener('click', () => state.abort?.abort());
addEventListener('beforeunload', (event) => {
  if (state.busy) event.preventDefault();
});

// ---- save ----
async function saving(work) {
  const say = (text, kind = '') => Object.assign($('saveState'), { textContent: text, className: kind });
  state.busy = true;
  update();
  try {
    await work(say, { nro: state.nro, toml: state.kit.link.get('/svr2007.toml'), files: state.files });
  } catch (error) {
    if (error.name === 'AbortError') say('');
    else say(error.name === 'QuotaExceededError' ? 'There is not enough free space.' : `Could not save: ${error.message}`, 'bad');
  } finally {
    state.busy = false;
    update();
  }
}
$('saveNro').addEventListener('click', () => {
  const link = document.createElement('a');
  link.href = URL.createObjectURL(new Blob([state.nro]));
  link.download = 'svr2007-nx.nro';
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href), 60000);
});
$('saveZip').addEventListener('click', () => saving(async (say, parts) => {
  say('Preparing the zip ...');
  await downloadZip(parts, 'svr2007-nx.zip', (f) => say(`Saving svr2007-nx.zip: ${Math.floor(f * 100)} %. Keep this tab open.`));
  say('svr2007-nx.zip is saved. Unpack it to the top of the SD card.', 'good');
}));
$('saveCard').addEventListener('click', () => saving(async (say, parts) => {
  const card = await showDirectoryPicker({ id: 'sdcard', mode: 'readwrite' });
  const folder = await writeCard(card, parts, (f, path) => say(`${Math.floor(f * 100)} %, ${path}`));
  say(`Done: the files are in ${folder}. Eject the card before you take it out.`, 'good');
}));

// ---- start ----
const cores = navigator.hardwareConcurrency || 4;
const suggested = Math.max(1, Math.min(cores - 1, (navigator.deviceMemory ?? 4) >= 8 ? 6 : 3));
for (let n = 1; n <= Math.min(cores, 12); n++) $('jobs').append(new Option(n, n, n === suggested, n === suggested));
if ('showDirectoryPicker' in globalThis) $('saveCard').hidden = $('cardHelp').hidden = false;
const stop = (text) => {
  $('unsupported').textContent = text;
  $('unsupported').hidden = false;
  $('iso').disabled = true;
};
if (!globalThis.isSecureContext) stop('Open this page over https.');
else if (!globalThis.DecompressionStream || !crypto.subtle) stop('This browser is too old. Use a current version of Chrome, Edge, Firefox or Safari.');
else {
  try {
    state.loading = loadManifest().then((manifest) => (state.manifest = manifest));
    await state.loading;
    $('kitSize').textContent = `${Math.round(Object.values(state.manifest.files).reduce((sum, f) => sum + f.size, 0) / 1e6)} MB`;
    update();
  } catch (error) {
    stop(`The build tools could not be found: ${error.message}. Reload the page to try again.`);
  }
}
