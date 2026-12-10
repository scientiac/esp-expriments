// index.h
#pragma once

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    :root {
      --bg: #f5f6f8;
      --card: #ffffff;
      --text: #141619;
      --muted: #667085;
      --border: #e4e7ec;
    }
    @media (prefers-color-scheme: dark) {
      :root {
        --bg: #0f1115;
        --card: #181b20;
        --text: #f2f4f7;
        --muted: #98a2b3;
        --border: #262b33;
      }
    }
    * { box-sizing: border-box; }
    body {
      margin: 0;
      padding: 24px;
      font-family: system-ui, -apple-system, sans-serif;
      background: var(--bg);
      color: var(--text);
    }
    .dash {
      max-width: 640px;
      margin: 0 auto;
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(240px, 1fr));
      gap: 14px;
    }
    .tile {
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: 10px;
      padding: 18px;
    }
    .label {
      font-size: 12px;
      text-transform: uppercase;
      letter-spacing: 0.06em;
      color: var(--muted);
      margin-bottom: 8px;
    }
    .value {
      font-size: 22px;
      font-weight: 600;
    }
  </style>
</head>
<body>
  <div class="dash" id="dash"></div>
  <script>
    const dash = document.getElementById('dash');
    let inflight = false;

    function render(data) {
      for (const [key, val] of Object.entries(data)) {
        const id = 'tile-' + key.replace(/[^a-zA-Z0-9_-]/g, '_');
        let valEl = document.getElementById(id);
        if (!valEl) {
          const tile = document.createElement('div');
          tile.className = 'tile';

          const label = document.createElement('div');
          label.className = 'label';
          label.textContent = key;

          valEl = document.createElement('div');
          valEl.className = 'value';
          valEl.id = id;

          tile.append(label, valEl);
          dash.appendChild(tile);
        }
        valEl.textContent = String(val);
      }
    }

    async function update() {
      if (inflight) return;
      inflight = true;
      try {
        const res = await fetch('/data', { cache: 'no-store' });
        if (res.ok) render(await res.json());
      } catch (_) {}
      finally { inflight = false; }
    }

    update();
    setInterval(update, 1000);
  </script>
</body>
</html>
)rawliteral";