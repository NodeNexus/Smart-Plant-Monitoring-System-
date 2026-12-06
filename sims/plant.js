// SmartPlantMonitor.ino: 4 s of water under 30%, 3 min to soak in, five tries at most.
import { clamp } from '../kit.js';
const WATER_BELOW = 30, BURST_MS = 4000, SOAK_MS = 180000, MAX_DRY_BURSTS = 5;

export default {
  speed: 30,
  note: 'Time runs 30 times faster here, and the pot dries out faster than a real one.',
  controls: [
    { type: 'range', id: 'warmth', label: 'Room temperature', min: 10, max: 40, value: 27, unit: '°C' },
    { type: 'switch', id: 'water', label: 'Water in the tank', value: true },
    { type: 'switch', id: 'probe', label: 'Soil probe connected', value: true },
  ],
  create: () => ({ wet: 44, soil: NaN, temperature: NaN, humidity: NaN, pump: false, startedAt: 0, stoppedAt: 0, everWatered: false, waterings: 0, dryBursts: 0, nextRead: 0, now: 0, shown: 0 }),
  step(s, c, dt, now) {
    s.now = now;
    s.wet = clamp(s.wet - dt * (0.01 + Math.max(0, c.warmth - 10) * 0.0022) + (s.pump && c.water ? dt * 5 : 0), 0, 100);
    if (!s.pump && now >= s.nextRead) {
      s.nextRead = now + 3000;
      s.temperature = c.warmth;
      s.humidity = clamp(62 - (c.warmth - 22) * 1.2, 20, 95);
      s.soil = c.probe ? s.wet : NaN;
    }
    if (s.pump) {
      s.shown = now + 12000; // long enough to notice at this speed
      if (now - s.startedAt >= BURST_MS) { s.pump = false; s.stoppedAt = now; }
      return;
    }
    if (s.soil >= WATER_BELOW) s.dryBursts = 0;
    const soaking = s.everWatered && now - s.stoppedAt < SOAK_MS;
    if (s.soil < WATER_BELOW && !soaking && s.dryBursts < MAX_DRY_BURSTS) { s.dryBursts++; start(s); }
  },
  get: {
    '/api/state': (s) => ({ temperature: s.temperature, humidity: s.humidity, soil: s.soil, pump: s.pump, waterings: s.waterings, status: status(s) }),
  },
  post: {
    '/api/water': (s) => {
      if (s.pump) return [409, 'Already watering.'];
      s.dryBursts = 0;
      start(s);
      return 'Watering once.';
    },
  },
  outputs: (s) => [['Pump', s.pump || s.now < s.shown]],
};

function start(s) {
  s.pump = s.everWatered = true;
  s.startedAt = s.now;
  s.waterings++;
}

function status(s) {
  if (s.pump) return 'Watering.';
  if (Number.isNaN(s.soil)) return 'The soil probe is not answering, so watering is paused.';
  if (s.dryBursts >= MAX_DRY_BURSTS && s.soil < WATER_BELOW) return 'Still dry after five waterings. Check the water tank.';
  return s.soil < WATER_BELOW ? 'Letting the last watering soak in.' : 'Moist enough.';
}
