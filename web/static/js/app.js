const form = document.getElementById('generate-form');
const modeSelect = document.getElementById('mode-select');
const threadsWrapper = document.getElementById('threads-wrapper');
const scheduleSelect = document.getElementById('schedule-select');
const chunkWrapper = document.getElementById('chunk-wrapper');
const statusEl = document.getElementById('status');
const imageEl = document.getElementById('fractal-image');
const statsEl = document.getElementById('stats');
const compareEl = document.getElementById('compare-output');

function formDataAsJson() {
  const data = new FormData(form);
  return Object.fromEntries(data.entries());
}

function updateVisibility() {
  const isParallel = modeSelect.value === 'parallel';
  threadsWrapper.style.display = isParallel ? 'flex' : 'none';

  const showChunk = scheduleSelect.value !== 'static';
  chunkWrapper.style.display = showChunk ? 'flex' : 'none';
}

async function postJson(url, payload) {
  const response = await fetch(url, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(payload),
  });
  const body = await response.json();
  if (!response.ok || body.status !== 'ok') {
    throw new Error(body.message || 'Request failed');
  }
  return body;
}

function renderStats(result) {
  statsEl.textContent = [
    `mode: ${result.mode}`,
    `threads: ${result.threads}`,
    `resolution: ${result.width}x${result.height}`,
    `max iterations: ${result.max_iterations}`,
    `schedule: ${result.schedule}`,
    `chunk size: ${result.chunk_size}`,
    `execution time (s): ${result.execution_time_seconds.toFixed(6)}`,
  ].join('\n');
}

document.getElementById('generate-btn').addEventListener('click', async () => {
  statusEl.textContent = 'Generating fractal...';
  try {
    const payload = formDataAsJson();
    const body = await postJson('/api/generate', payload);
    const result = body.result;
    imageEl.src = `${result.image_url}?t=${Date.now()}`;
    renderStats(result);
    statusEl.textContent = 'Generation complete.';
  } catch (error) {
    statusEl.textContent = `Error: ${error.message}`;
  }
});

document.getElementById('compare-btn').addEventListener('click', async () => {
  statusEl.textContent = 'Running serial and parallel comparison...';
  try {
    const payload = formDataAsJson();
    const body = await postJson('/api/compare', payload);
    compareEl.textContent = [
      `serial (s):   ${body.serial.execution_time_seconds.toFixed(6)}`,
      `parallel (s): ${body.parallel.execution_time_seconds.toFixed(6)}`,
      `speedup:      ${body.speedup.toFixed(2)}x`,
    ].join('\n');
    statusEl.textContent = 'Comparison complete.';
  } catch (error) {
    statusEl.textContent = `Error: ${error.message}`;
  }
});

modeSelect.addEventListener('change', updateVisibility);
scheduleSelect.addEventListener('change', updateVisibility);
updateVisibility();
