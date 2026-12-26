#!/usr/bin/env node
// Serves the built web UI together with a mocked API, so the UI can be worked on without a running Apollo.
//
// Usage:
//   npm run build            (writes the UI to build/assets/web)
//   node scripts/web_preview.mjs
//
// Environment variables:
//   PORT     Port to listen on (default: 47991)
//   WEB_DIR  Directory with the built UI, relative to the repository root (default: build/assets/web)
//
// The mock keeps its state in memory. These URLs switch it:
//   /__mock/scenario/idle | streaming | driver-failed | fresh
//   /__mock/locale/<locale>   e.g. /__mock/locale/tr
import fs from 'node:fs';
import http from 'node:http';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const repoRoot = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const webDir = path.resolve(repoRoot, process.env.WEB_DIR ?? 'build/assets/web');
const port = Number(process.env.PORT ?? 47991);

const pages = {
  '/': 'index.html',
  '/pin': 'pin.html',
  '/apps': 'apps.html',
  '/config': 'config.html',
  '/password': 'password.html',
  '/troubleshooting': 'troubleshooting.html',
  '/welcome': 'welcome.html',
  '/login': 'login.html',
};

const mimeTypes = {
  '.html': 'text/html; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.png': 'image/png',
  '.ico': 'image/x-icon',
  '.svg': 'image/svg+xml',
  '.woff2': 'font/woff2',
  '.woff': 'font/woff',
  '.ttf': 'font/ttf',
};

const state = {
  scenario: 'streaming',
  locale: 'en',
  apps: [
    { name: 'Desktop', uuid: 'A1B2C3D4-0001-4000-8000-000000000001', cmd: '', 'image-path': 'desktop.png', 'virtual-display': false },
    { name: 'Steam Big Picture', uuid: 'A1B2C3D4-0002-4000-8000-000000000002', cmd: 'steam://open/bigpicture', 'image-path': 'steam.png', 'auto-detach': true },
    { name: 'Cyberpunk 2077', uuid: 'A1B2C3D4-0003-4000-8000-000000000003', cmd: 'D:\\Games\\Cyberpunk 2077\\bin\\x64\\Cyberpunk2077.exe', 'image-path': '', elevated: false },
    { name: 'Notepad', uuid: 'A1B2C3D4-0004-4000-8000-000000000004', cmd: 'notepad.exe', 'image-path': '' },
    { name: 'Virtual Display', uuid: '8902CB19-674A-403D-A587-41B092E900BA', cmd: '', 'image-path': 'virtual_desktop.png', 'virtual-display': true },
  ],
  clients: [
    { name: 'Living Room TV', uuid: 'C0000000-0000-4000-8000-000000000001', perm: '50331648', display_mode: '', do: [], undo: [], allow_client_commands: true, always_use_virtual_display: false, enable_legacy_ordering: true },
    { name: 'Steam Deck', uuid: 'C0000000-0000-4000-8000-000000000002', perm: '16777216', display_mode: '1280x800x60', do: [], undo: [], allow_client_commands: true, always_use_virtual_display: true, enable_legacy_ordering: true },
    { name: 'Pixel 9', uuid: 'C0000000-0000-4000-8000-000000000003', perm: '4194304', display_mode: '', do: [], undo: [], allow_client_commands: false, always_use_virtual_display: false, enable_legacy_ordering: false },
  ],
  config: {
    locale: 'en',
    sunshine_name: 'Workstation',
    headless_mode: 'enabled',
    nvenc_preset: '1',
    min_log_level: '2',
  },
};

function stamp(offsetSeconds) {
  const date = new Date(Date.now() - offsetSeconds * 1000);
  const pad = (value, length = 2) => String(value).padStart(length, '0');
  return `[${date.getFullYear()}-${pad(date.getMonth() + 1)}-${pad(date.getDate())} ` +
    `${pad(date.getHours())}:${pad(date.getMinutes())}:${pad(date.getSeconds())}.${pad(date.getMilliseconds(), 3)}]`;
}

function logs() {
  const lines = [
    [7300, 'Info: Apollo version: 0.4.10 commit: adc5c5a0'],
    [7300, "Info: config: 'headless_mode' = enabled"],
    [7299, 'Info: Compiling shaders...'],
    [7299, 'Info: Compiled shaders'],
    [7298, 'Info: Creating a temporary virtual display to probe for encoders...'],
    [7297, 'Info: Trying encoder [nvenc]'],
    [7296, 'Info: \nDevice Description : NVIDIA GeForce RTX 4070\nDevice Vendor ID   : 0x000010DE\nCapture size       : 800x600'],
    [7296, 'Error: NvEnc: encoding format is not supported by the gpu'],
    [7296, 'Info: Found H.264 encoder: h264_nvenc [nvenc]'],
    [7296, 'Info: Found HEVC encoder: hevc_nvenc [nvenc]'],
    [7295, 'Info: Holding back the removal of the virtual display until the driver has finished setting it up'],
    [7294, 'Info: The removal of the virtual display was held back for 1008 ms'],
    [7294, 'Info: Temporary virtual display removed'],
    [7294, 'Info: Configuration UI available at [https://localhost:47990]'],
    [7293, 'Info: Registered Apollo mDNS service'],
  ];

  if (state.scenario === 'driver-failed') {
    lines.push(
      [900, 'Warning: Virtual display driver stopped responding'],
      [888, 'Warning: The virtual display driver device [ROOT\\DISPLAY\\0000] is not running (status 0x1802401, problem code 43)'],
      [878, 'Info: Restarting the virtual display driver device'],
      [870, 'Error: Restarting the virtual display driver device failed with error 5'],
      [870, 'Warning: Virtual display driver is still unavailable'],
    );
  }

  if (state.scenario === 'streaming' || state.scenario === 'driver-failed') {
    lines.push(
      [640, 'Info: Virtual Display created at \\\\.\\DISPLAY109'],
      [639, 'Info: Executing [Desktop]'],
      [638, 'Info: New streaming session started [active sessions: 1]'],
      [637, 'Info: CLIENT CONNECTED'],
      [636, 'Info: Desktop resolution [2560x1440]'],
      [636, 'Info: Desktop format [DXGI_FORMAT_R16G16B16A16_FLOAT]'],
      [636, 'Info: Display refresh rate [120Hz]'],
      [636, 'Info: Requested frame rate [120fps]'],
      [636, 'Info: Client dynamicRange: 1, Display is HDR: true'],
      [636, 'Info: Creating encoder [hevc_nvenc]'],
      [636, 'Info: Color coding: HDR (Rec. 2020 + SMPTE 2084 PQ)'],
      [636, 'Info: Color depth: 10-bit'],
      [636, 'Info: NvEnc: created encoder HEVC P1 async 10-bit two-pass rfi'],
      [635, 'Info: Opus initialized: 48 kHz, 2 channels, 512 kbps (total), LOWDELAY'],
      [120, 'Warning: Encoder is running behind, dropping a frame'],
    );
  } else if (state.scenario === 'idle') {
    lines.push(
      [3600, 'Info: CLIENT CONNECTED'],
      [1800, 'Info: CLIENT DISCONNECTED'],
      [1799, 'Info: Session pausing for app [Desktop].'],
    );
  }

  return lines.map(([offset, text]) => `${stamp(offset)}: ${text}`).join('\n') + '\n';
}

function currentApp() {
  return state.scenario === 'streaming' || state.scenario === 'driver-failed' ? state.apps[0].uuid : '';
}

function clients() {
  if (state.scenario === 'fresh') {
    return [];
  }
  return state.clients.map((client, index) => ({
    ...client,
    connected: (state.scenario === 'streaming' || state.scenario === 'driver-failed') && index === 0,
  }));
}

function send(response, status, body, type = 'application/json; charset=utf-8') {
  const data = typeof body === 'string' || Buffer.isBuffer(body) ? body : JSON.stringify(body);
  response.writeHead(status, { 'Content-Type': type, 'Cache-Control': 'no-store' });
  response.end(data);
}

function api(request, response, url) {
  const route = `${request.method} ${url.pathname}`;
  switch (route) {
    case 'GET /api/configLocale':
      return send(response, 200, { status: true, locale: state.locale });
    case 'GET /api/config':
      return send(response, 200, {
        status: true,
        platform: 'windows',
        version: '0.4.10',
        vdisplayStatus: state.scenario === 'driver-failed' ? -1 : 0,
        ...state.config,
        locale: state.locale,
      });
    case 'GET /api/apps':
      return send(response, 200, {
        apps: state.scenario === 'fresh' ? state.apps.slice(-1) : state.apps,
        current_app: currentApp(),
        host_uuid: 'B0000000-0000-4000-8000-0000000000AA',
        host_name: state.config.sunshine_name,
      });
    case 'GET /api/clients/list':
      return send(response, 200, { status: true, platform: 'windows', named_certs: clients() });
    case 'GET /api/logs':
      return send(response, 200, logs(), 'text/plain; charset=utf-8');
    case 'POST /api/otp':
      return send(response, 200, { status: true, otp: '4821', ip: '192.168.1.20', name: state.config.sunshine_name, message: 'OTP will expire in 3 minutes.' });
    case 'POST /api/apps/close':
      state.scenario = 'idle';
      return send(response, 200, { status: true });
    case 'POST /api/login':
      return send(response, 200, { status: true });
    default:
      if (request.method === 'POST' && url.pathname.startsWith('/api/')) {
        // Everything else is accepted without doing anything
        return send(response, 200, { status: true });
      }
      return send(response, 404, { status: false, error: 'Not found' });
  }
}

const server = http.createServer((request, response) => {
  const url = new URL(request.url, `http://${request.headers.host}`);
  const pathname = url.pathname.length > 1 ? url.pathname.replace(/\/$/, '') : url.pathname;

  if (pathname.startsWith('/__mock/')) {
    const [, , key, value] = pathname.split('/');
    if (key === 'scenario' && ['idle', 'streaming', 'driver-failed', 'fresh'].includes(value)) {
      state.scenario = value;
    } else if (key === 'locale' && /^[a-zA-Z_]+$/.test(value ?? '')) {
      state.locale = value;
    } else {
      return send(response, 400, { status: false });
    }
    return send(response, 200, { status: true, scenario: state.scenario, locale: state.locale });
  }

  if (pathname.startsWith('/api/')) {
    return api(request, response, url);
  }

  const file = path.resolve(webDir, pages[pathname] ?? '.' + pathname);
  if (!file.startsWith(webDir) || !fs.existsSync(file) || !fs.statSync(file).isFile()) {
    return send(response, 404, 'Not found', 'text/plain; charset=utf-8');
  }

  send(response, 200, fs.readFileSync(file), mimeTypes[path.extname(file)] ?? 'application/octet-stream');
});

server.listen(port, '127.0.0.1', () => {
  console.log(`Apollo web UI preview: http://localhost:${port} (serving ${webDir})`);
});
