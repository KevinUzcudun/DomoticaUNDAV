
#ifndef INDEX_H
#define INDEX_H

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html lang="es">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Domótica ESP32 - Nodo Central</title>
  <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif; }
    body { background-color: #1c1c1e; color: #e5e5ea; padding: 20px; display: flex; flex-direction: column; align-items: center; }
    h1 { color: #f2f2f7; font-size: 1.5rem; font-weight: 500; margin-bottom: 25px; letter-spacing: 0.5px; text-align: center;}
    .dashboard { width: 100%; max-width: 600px; display: flex; flex-direction: column; gap: 15px; }
    .sensor-row { display: flex; gap: 15px; width: 100%; }
    .sensor-card { flex: 1; background: #2c2c2e; border-radius: 16px; padding: 20px; display: flex; align-items: center; gap: 15px; box-shadow: 0 4px 6px rgba(0,0,0,0.3); }
    .icon-bg { width: 45px; height: 45px; border-radius: 50%; display: flex; justify-content: center; align-items: center; font-size: 1.2rem; }
    .icon-temp { background: rgba(255, 69, 58, 0.15); color: #ff453a; }
    .icon-hum { background: rgba(10, 132, 255, 0.15); color: #0a84ff; }
    .sensor-info { display: flex; flex-direction: column; }
    .sensor-label { font-size: 0.85rem; color: #8e8e93; font-weight: 500; margin-bottom: 4px; }
    .sensor-value { font-size: 1.5rem; font-weight: 600; color: #ffffff; }
    .chart-card { background: #2c2c2e; border-radius: 16px; padding: 20px; width: 100%; box-shadow: 0 4px 6px rgba(0,0,0,0.3); }
    .chart-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 10px; }
    .chart-title { font-size: 1rem; color: #e5e5ea; font-weight: 500; }
    .chart-container { position: relative; height: 200px; width: 100%; }
    .relay-row { display: flex; gap: 15px; width: 100%; justify-content: space-between; }
    .relay-card { flex: 1; background: #2c2c2e; border-radius: 16px; padding: 20px 15px; display: flex; flex-direction: column; align-items: center; gap: 12px; box-shadow: 0 4px 6px rgba(0,0,0,0.3); transition: all 0.3s; }
    .relay-card.active { background: #3a3a3c; }
    .lamp-icon { width: 32px; height: 32px; fill: #8e8e93; transition: fill 0.3s, filter 0.3s; }
    .relay-card.active .lamp-icon { fill: #ffd60a; filter: drop-shadow(0 0 8px rgba(255, 214, 10, 0.6)); }
    .relay-name { font-size: 0.9rem; color: #d1d1d6; font-weight: 500; }
    .switch { position: relative; display: inline-block; width: 50px; height: 28px; }
    .switch input { opacity: 0; width: 0; height: 0; }
    .slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background-color: #48484a; transition: .4s; border-radius: 34px; }
    .slider:before { position: absolute; content: ""; height: 20px; width: 20px; left: 4px; bottom: 4px; background-color: white; transition: .4s; border-radius: 50%; box-shadow: 0 2px 4px rgba(0,0,0,0.2); }
    input:checked + .slider { background-color: #32d74b; }
    input:checked + .slider:before { transform: translateX(22px); }
  </style>
</head>
<body>
  <h1>Centro de Control Domótico</h1>
  <div class="dashboard">
    <div class="sensor-row">
      <div class="sensor-card">
        <div class="icon-bg icon-temp">🌡️</div>
        <div class="sensor-info">
          <span class="sensor-label">Temperatura</span>
          <span class="sensor-value" id="tempVal">-- °C</span>
        </div>
      </div>
      <div class="sensor-card">
        <div class="icon-bg icon-hum">💧</div>
        <div class="sensor-info">
          <span class="sensor-label">Humedad</span>
          <span class="sensor-value" id="humVal">-- %</span>
        </div>
      </div>
    </div>

    <div class="chart-card">
      <div class="chart-header"><span class="chart-title">Gas (MQ-2) - Nodo Remoto</span></div>
      <div class="chart-container"><canvas id="mq2Chart"></canvas></div>
    </div>

    <div class="relay-row">
      <div class="relay-card" id="cardR2">
        <svg class="lamp-icon" viewBox="0 0 24 24"><path d="M12,2A7,7,0,0,0,5,9c0,2.38,1.19,4.47,3,5.74V17a1,1,0,0,0,1,1h6a1,1,0,0,0,1-1V14.74c1.81-1.27,3-3.36,3-5.74A7,7,0,0,0,12,2ZM14,20H10a1,1,0,0,0,0,2h4a1,1,0,0,0,0-2Z"/></svg>
        <span class="relay-name">Relé 2</span>
        <label class="switch"><input type="checkbox" id="checkR2" onchange="toggleRelay(2, this.checked)"><span class="slider"></span></label>
      </div>
      <div class="relay-card" id="cardR3">
        <svg class="lamp-icon" viewBox="0 0 24 24"><path d="M12,2A7,7,0,0,0,5,9c0,2.38,1.19,4.47,3,5.74V17a1,1,0,0,0,1,1h6a1,1,0,0,0,1-1V14.74c1.81-1.27,3-3.36,3-5.74A7,7,0,0,0,12,2ZM14,20H10a1,1,0,0,0,0,2h4a1,1,0,0,0,0-2Z"/></svg>
        <span class="relay-name">Relé 3</span>
        <label class="switch"><input type="checkbox" id="checkR3" onchange="toggleRelay(3, this.checked)"><span class="slider"></span></label>
      </div>
      <div class="relay-card" id="cardR4">
        <svg class="lamp-icon" viewBox="0 0 24 24"><path d="M12,2A7,7,0,0,0,5,9c0,2.38,1.19,4.47,3,5.74V17a1,1,0,0,0,1,1h6a1,1,0,0,0,1-1V14.74c1.81-1.27,3-3.36,3-5.74A7,7,0,0,0,12,2ZM14,20H10a1,1,0,0,0,0,2h4a1,1,0,0,0,0-2Z"/></svg>
        <span class="relay-name">Relé 4</span>
        <label class="switch"><input type="checkbox" id="checkR4" onchange="toggleRelay(4, this.checked)"><span class="slider"></span></label>
      </div>
    </div>
  </div>

  <script>
    const MAX_POINTS = 15;
    const bloqueoReles = { 2: 0, 3: 0, 4: 0 };

    Chart.defaults.color = '#8e8e93';
    Chart.defaults.font.family = '-apple-system, BlinkMacSystemFont, "Segoe UI", Roboto';

    const ctx = document.getElementById('mq2Chart').getContext('2d');
    const gradient = ctx.createLinearGradient(0, 0, 0, 200);
    gradient.addColorStop(0, 'rgba(50, 215, 75, 0.4)');
    gradient.addColorStop(1, 'rgba(50, 215, 75, 0.0)');

    const mq2Chart = new Chart(ctx, {
      type: 'line',
      data: {
        labels: [],
        datasets: [
          { label: 'PPM', data: [], borderColor: '#32d74b', backgroundColor: gradient, fill: true, tension: 0.4, borderWidth: 2, pointRadius: 0, pointHitRadius: 10 },
          { label: 'Normal', data: [], borderColor: '#30d158', borderDash: [4, 4], borderWidth: 1, pointRadius: 0 },
          { label: 'Moderado', data: [], borderColor: '#ffd60a', borderDash: [4, 4], borderWidth: 1, pointRadius: 0 },
          { label: 'Crítico', data: [], borderColor: '#ff453a', borderDash: [4, 4], borderWidth: 1, pointRadius: 0 }
        ]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        scales: {
          x: { grid: { display: false }, ticks: { maxTicksLimit: 5 } },
          y: { grid: { color: '#3a3a3c' }, suggestedMin: 0, suggestedMax: 2000 }
        },
        plugins: { legend: { display: false }, tooltip: { mode: 'index', intersect: false } }
      }
    });

    function updateSwitchUI(id, state) {
      document.getElementById('check' + id).checked = state;
      const card = document.getElementById('card' + id);
      if (state) card.classList.add('active');
      else card.classList.remove('active');
    }

    async function fetchData() {
      const controller = new AbortController();
      const timeoutId = setTimeout(() => controller.abort(), 3000);

      try {
        const res = await fetch('/api/data', { cache: 'no-store', signal: controller.signal });
        const data = await res.json();

        document.getElementById('tempVal').innerText = data.temp + ' °C';
        document.getElementById('humVal').innerText = data.hum + ' %';

        const ahora = Date.now();
        if (ahora > bloqueoReles[2]) updateSwitchUI('R2', data.r2);
        if (ahora > bloqueoReles[3]) updateSwitchUI('R3', data.r3);
        if (ahora > bloqueoReles[4]) updateSwitchUI('R4', data.r4);

        const now = new Date();
        const timeStr = now.getHours().toString().padStart(2, '0') + ':' + now.getMinutes().toString().padStart(2, '0');
        mq2Chart.data.labels.push(timeStr);
        mq2Chart.data.datasets[0].data.push(data.mq2);
        mq2Chart.data.datasets[1].data.push(500);
        mq2Chart.data.datasets[2].data.push(1500);
        mq2Chart.data.datasets[3].data.push(2000);

        if (mq2Chart.data.labels.length > MAX_POINTS) {
          mq2Chart.data.labels.shift();
          mq2Chart.data.datasets.forEach(ds => ds.data.shift());
        }
        mq2Chart.update('none');
      } catch (e) {
        // Ignora timeouts puntuales sin acumular peticiones
      } finally {
        clearTimeout(timeoutId);
        setTimeout(fetchData, 2000);
      }
    }

    async function toggleRelay(id, state) {
      bloqueoReles[id] = Date.now() + 3000;
      updateSwitchUI('R' + id, state);

      try {
        const res = await fetch(`/api/relay?id=${id}&state=${state ? 1 : 0}`, { cache: 'no-store' });
        if (!res.ok) throw new Error('Error HTTP');
      } catch (e) {
        bloqueoReles[id] = 0;
        updateSwitchUI('R' + id, !state);
      }
    }

    fetchData();
  </script>
</body>
</html>
)rawliteral";

#endif
