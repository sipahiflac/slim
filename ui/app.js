var PATTERNS = [
  { name: 'PATTERN 1', steps: ['A','>','-','-','B','>','>','>','A','>','-','-','B','>',['C','C'],['C','C']], fx: ['circle',null,null,null,'triangle',null,null,null,'circle',null,null,null,null,null,'square','square'] },
  { name: 'PATTERN 2', steps: ['A','-','C','-','B','-','C','-','A','-','C','-','B','B','C','-'], fx: [null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null] },
  { name: 'PATTERN 3', steps: ['A','-','B','C',['B','B'],'-','C','C','A','-','B','C','B','B','C','C'], fx: [null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null] },
  { name: 'PATTERN 4', steps: ['A','-','-','C','-','B','-','C','A','-','C','-','-','B','B','C'], fx: [null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null] },
  { name: 'PATTERN 5', steps: ['A','-','C','-','-','B','-','C','A','-','C','-','-','B','C','-'], fx: [null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null] },
  { name: 'PATTERN 6', steps: ['A','-','-','C','-','-','B','-','A','C','-','-','B','-','C','C'], fx: [null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null] },
  { name: 'PATTERN 7', steps: ['A','-','B','-','C','-','-','B','-','A','C',['A','A'],'B','-','C','-'], fx: [null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null] },
  { name: 'PATTERN 8', steps: ['A','C','-','C','B','-','C','-','A','C','B','-','C','-','B','C'], fx: [null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null] },
  { name: 'PATTERN 9', steps: ['A','-','-','-','-','C','B','-','A','-','C','-','-','B','-','C'], fx: [null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null] },
  { name: 'PATTERN 10', steps: ['A',['A','A'],['B','-'],['B','-'],'-','-','A',['C','-'],'-','C','B','-','A','B','C','-'], fx: [null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null] },
  { name: 'PATTERN 11', steps: ['A','-','B','>','>',['A','A'],'B','>','A','>','B','A','A','>','B','B'], fx: [null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null] },
  { name: 'PATTERN 12', steps: ['-','C','B','C','A','-','-','-','-','C','B','C','A','-','-','C'], fx: [null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null] },
  { name: 'PATTERN 13', steps: ['A','C','-','>','A','C','-','-','A','C','-','>','A','C','B','B'], fx: ['circle',null,null,null,null,'circle',null,null,'circle',null,null,null,null,null,null,null] },
  { name: 'PATTERN 14', steps: ['A','>','>','>','-','-','-','C','C','>','>','B',['A','A'],'>','C','-'], fx: ['circle',null,null,null,'triangle',null,'circle','square','circle',null,'triangle',null,'circle','square','square','square'] },
  { name: 'PATTERN 15', steps: ['A','>','C','C','A','>','>','C','A','>','>','B','A','B','B',['B','B']], fx: ['circle',null,null,null,null,null,null,null,'circle','triangle','square','circle',null,null,null,null] },
  { name: 'PATTERN 16', steps: ['A','-','-',['C','C'],'-','-','B','-','A','-','-','C','-','-','B','C'], fx: [null,null,null,null,null,null,'square',null,'triangle',null,null,null,null,null,'circle',null] },
  { name: 'PATTERN 17', steps: ['A','>','>','>','B','B','B','B','C','>','C','>','A','>','A','>'], fx: ['circle',null,null,null,null,null,null,'triangle',null,null,null,null,'square',null,'circle',null] }
];
var PATTERN_LIMIT = 99;
var FX_RACK_ORDER = [null, 'circle', 'triangle', 'square'];
var DEFAULT_FX_MODULE_ORDER = ['distort', 'delay', 'autoPan', 'reverse', 'tapeStop', 'filter', 'reverb'];

function normaliseFxOrder(order) {
  var out = [];
  if (Array.isArray(order)) {
    order.forEach(function (name) {
      if (DEFAULT_FX_MODULE_ORDER.indexOf(name) >= 0 && out.indexOf(name) < 0) out.push(name);
    });
  }
  DEFAULT_FX_MODULE_ORDER.forEach(function (name) {
    if (out.indexOf(name) < 0) out.push(name);
  });
  return out;
}

function defaultFxRack(rackName) {
  var base = {
    distortOn: true, distortAmount: 0, distortTone: 0.5, distortTypeV2: 0,
    delayOn: true, delayAmount: 0, delayFeedback: 0.28, delayFilter: 0.5, delayPingPong: false, delayTimeV2: 5,
    autoPanOn: true, autoPanSpread: 0, autoPanShape: 0, autoPanRate: 2,
    reverseOn: false, reverseLength: 0,
    tapeStopOn: false, tapeStopSpeed: 0.45,
    filterOn: true, filterAmount: 0, filterResonance: 0.15, filterType: 0, filterSlope: 0,
    reverbOn: false, reverbMix: 0.35, reverbDecay: 0.50, reverbTone: 0.55, reverbSize: 1,
    fxOrder: DEFAULT_FX_MODULE_ORDER.slice()
  };
  if (rackName === 'circle') {
    base.distortAmount = 0.22; base.distortTypeV2 = 0; base.delayAmount = 0.35; base.delayFeedback = 0.30; base.delayFilter = 0.42; base.delayTimeV2 = 5; base.autoPanSpread = 0.50;
  } else if (rackName === 'triangle') {
    base.reverseOn = true; base.filterAmount = 0.30;
  } else if (rackName === 'square') {
    base.distortAmount = 0.20; base.distortTypeV2 = 4; base.delayAmount = 0.25; base.delayFeedback = 0.32; base.delayFilter = 0.45; base.delayPingPong = true; base.delayTimeV2 = 7; base.autoPanSpread = 0.25; base.filterAmount = 0.18;
  }
  return base;
}

function emptyFxSteps() { return Array(16).fill(null); }

var state = {
  nodeId: null,
  data: null,
  slices: [],
  seqTimer: null,
  subTimer: null,
  seqStep: 0,
  pattern: 0,
  customPattern: null,
  customSourceSlot: 1,
  pendingPattern: null,
  pendingMemoryPattern: null,
  fixed: {},
  pendingFixed: null,
  sliceHistory: [null, null, null, null],
  historySequence: 0,
  activeHistoryId: null,
  slicePinned: { A: false, B: false, C: false },
  sliceUndo: [],
  nativeSyncTimer: null,
  pendingProjectRestore: null,
  lastNativeStep: -1,
  cutEditor: { open: false, grade: 'A', zoom: 1, center: .5, drag: null },
  midiRecallRevision: -1,
  texture: null,
  fxRacks: { circle: defaultFxRack('circle'), triangle: defaultFxRack('triangle'), square: defaultFxRack('square') },
  editingRack: 'circle',
  outputGainDb: 0,
  knobDrag: null,
  isStandalone: true,
  hostBpm: 120,
  transientModel: 'I',
  detectedTempo: null,
  midiGate: false,
  midiGateRevision: -1,
  midiStartTimer: null,
  midiOwnsTransport: false,
  windowScale: 1,
  silenceMode: 'texture',
  playing: false,
  paused: false,
  activeTapeStop: false,
  playback: null,
  heldSource: null,
  animation: null,
  stepMode: 'steps',
  stepMod: {
    gain: [0.7, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7],
    pitch: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
    pan: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
  },
  modBarDrag: null
};

var $ = function (id) { return document.getElementById(id); };
var fileInput = $('fileInput');
var canvas = $('waveform');
var sliceList = $('sliceList');

function emit(event, payload) {
  try {
    if (window.__JUCE__ && window.__JUCE__.backend && window.__JUCE__.backend.emitEvent) {
      window.__JUCE__.backend.emitEvent(event, payload || {});
      return true;
    }
  } catch (error) {}
  return false;
}

function currentBpm() {
  var value = state.isStandalone ? +$('bpm').value : state.hostBpm;
  return state.isStandalone
    ? Math.max(40, Math.min(260, value || 120))
    : Math.max(20, Math.min(400, value || 120));
}

function pick() {
  var id = 'sample_' + Date.now();
  setStatus('Opening sample browser…');
  if (!emit('browseSample', { nodeId: id })) fileInput.click();
}

function waveformPeaks(data) {
  if (!data) return [];
  if (Array.isArray(data._cachedPeaks)) return data._cachedPeaks;
  var result = [];
  if (typeof data.peaksCsv === 'string' && data.peaksCsv.length) {
    var parts = data.peaksCsv.split(',');
    result = new Array(parts.length);
    for (var i = 0; i < parts.length; i++) result[i] = +parts[i] || 0;
  } else if (Array.isArray(data.peaks)) {
    result = data.peaks;
  } else if (data.peaks && typeof data.peaks === 'object') {
    result = Object.keys(data.peaks).sort(function (a, b) { return (+a) - (+b); }).map(function (key) { return +data.peaks[key] || 0; });
  }
  data._cachedPeaks = result;
  return result;
}

function percentile(values, amount) {
  var sorted = values.slice().sort(function (a, b) { return a - b; });
  return sorted[Math.max(0, Math.min(sorted.length - 1, Math.floor(amount * (sorted.length - 1))))] || 0;
}

function normalise(values) {
  var low = percentile(values, 0.08);
  var high = percentile(values, 0.94);
  var span = Math.max(0.000001, high - low);
  return values.map(function (value) { return Math.max(0, Math.min(1, (value - low) / span)); });
}

function findTextureRegion(envelope, rate) {
  if (!envelope.length || rate <= 0) return null;
  var windowSize = Math.max(8, Math.min(envelope.length, Math.round(rate * 0.1)));
  var hop = Math.max(1, Math.round(windowSize / 4));
  var regions = [];

  for (var start = 0; start + windowSize <= envelope.length; start += hop) {
    var sum = 0;
    var peak = 0;
    for (var i = start; i < start + windowSize; i++) {
      sum += envelope[i] * envelope[i];
      peak = Math.max(peak, envelope[i]);
    }
    regions.push({ start: start, end: start + windowSize, rms: Math.sqrt(sum / windowSize), peak: peak });
  }

  if (!regions.length) return null;
  var rmsValues = regions.map(function (region) { return region.rms; });
  var referenceRms = percentile(rmsValues, 0.65);
  var referencePeak = percentile(envelope, 0.98);
  var rmsLimit = Math.max(0.00008, referenceRms * 0.1);
  var peakLimit = Math.max(0.0005, referencePeak * 0.16);
  var candidates = regions.filter(function (region) {
    return region.rms > 0.000001 && region.rms <= rmsLimit && region.peak <= peakLimit;
  });

  // Prefer the richest region that is still genuinely quiet, instead of a
  // digital-zero gap. This keeps room tone and low-level texture audible.
  candidates.sort(function (a, b) { return b.rms - a.rms; });
  return candidates[0] || null;
}

function estimateTempo(envelope, rate) {
  var frameSize = Math.max(16, Math.round(rate * 0.02));
  var hop = Math.max(8, Math.round(rate * 0.01));
  var energies = [];
  for (var start = 0; start + frameSize < envelope.length; start += hop) {
    var sum = 0;
    for (var i = start; i < start + frameSize; i++) sum += envelope[i] * envelope[i];
    energies.push(Math.sqrt(sum / frameSize));
  }
  if (energies.length < 32) return null;
  var novelty = energies.map(function (value, index) {
    return Math.max(0, Math.log1p(value * 80) - Math.log1p((energies[index - 1] || value) * 80));
  });
  var mean = novelty.reduce(function (sum, value) { return sum + value; }, 0) / novelty.length;
  var variance = novelty.reduce(function (sum, value) { return sum + Math.pow(value - mean, 2); }, 0);
  if (variance < 0.000001) return null;
  var frameSeconds = hop / rate;
  function correlation(lag) {
    if (lag < 2 || lag >= novelty.length / 2) return 0;
    var left = 0;
    var right = 0;
    var cross = 0;
    for (var index = lag; index < novelty.length; index++) {
      var a = novelty[index] - mean;
      var b = novelty[index - lag] - mean;
      left += a * a;
      right += b * b;
      cross += a * b;
    }
    return cross / Math.sqrt(Math.max(0.000001, left * right));
  }
  var candidates = [];
  for (var bpm = 50; bpm <= 200; bpm++) {
    var beatLag = Math.round((60 / bpm) / frameSeconds);
    var score = .62 * correlation(beatLag) + .25 * correlation(beatLag * 2) + .13 * correlation(Math.round(beatLag / 2));
    candidates.push({ bpm: bpm, score: score });
  }
  candidates.sort(function (left, right) { return right.score - left.score; });
  var best = candidates[0];
  var second = candidates.slice(4).reduce(function (value, candidate) { return Math.max(value, candidate.score); }, -1);
  var confidence = (best.score - second) / Math.max(0.08, Math.abs(best.score));
  return { bpm: best.bpm, confidence: Math.max(0, Math.min(1, confidence)), score: best.score };
}

function snapOnsetsToTempo(onsets, tempo, rate, minDistance) {
  if (!tempo || tempo.confidence < .18 || tempo.score < .28) return onsets;
  var grid = (60 / tempo.bpm) * rate / 4;
  var tolerance = Math.max(rate * .012, grid * .18);
  var snapped = onsets.map(function (onset) {
    var target = Math.round(onset.pos / grid) * grid;
    return Math.abs(target - onset.pos) <= tolerance ? { pos: Math.max(0, Math.round(target)), strength: onset.strength } : onset;
  }).sort(function (left, right) { return left.pos - right.pos; });
  var result = [];
  snapped.forEach(function (onset) {
    if (!result.length || onset.pos - result[result.length - 1].pos >= minDistance) result.push(onset);
    else if (onset.strength > result[result.length - 1].strength) result[result.length - 1] = onset;
  });
  return result;
}

function normaliseMax(values) {
  var max = 0;
  for (var i = 0; i < values.length; i++) if (values[i] > max) max = values[i];
  if (max <= 0.000001) return values.map(function () { return 0; });
  return values.map(function (v) { return Math.max(0, Math.min(1, v / max)); });
}

function analyse() {
  if (!state.data) return;
  var data = state.data;
  var raw = data.peaks || [];
  var sampleCount = Math.floor(raw.length / 2);
  if (!sampleCount) return;

  var lowProfile = typeof data.lowBandCsv === 'string' && data.lowBandCsv.length
    ? data.lowBandCsv.split(',').map(Number) : [];
  var midProfile = typeof data.midBandCsv === 'string' && data.midBandCsv.length
    ? data.midBandCsv.split(',').map(Number) : [];
  var highProfile = typeof data.highBandCsv === 'string' && data.highBandCsv.length
    ? data.highBandCsv.split(',').map(Number) : [];
  var textureProfile = typeof data.textureCsv === 'string' && data.textureCsv.length
    ? data.textureCsv.split(',').map(Number) : [];
  var rate = sampleCount / Math.max(0.001, data.duration || 1);
  var envelope = [];

  for (var i = 0; i < sampleCount; i++) {
    envelope.push(Math.max(Math.abs(+raw[i * 2] || 0), Math.abs(+raw[i * 2 + 1] || 0)));
  }

  // Ensure profiles have valid values
  var hasMultiBand = lowProfile.length === sampleCount && highProfile.length === sampleCount;
  if (!hasMultiBand) {
    lowProfile = [];
    midProfile = [];
    highProfile = [];
    for (var bi = 0; bi < sampleCount; bi++) {
      var tex = textureProfile[bi] || 0;
      var amp = envelope[bi] || 0;
      lowProfile.push(amp * Math.max(0, 1 - tex * 1.5));
      highProfile.push(amp * Math.min(1, tex * 1.4));
      midProfile.push(amp * Math.max(0, 1 - Math.abs(tex - 0.4) * 2));
    }
  }

  state.texture = findTextureRegion(envelope, rate);

  var tempo = state.transientModel === 'II' ? estimateTempo(envelope, rate) : null;
  state.detectedTempo = tempo;

  // ====================================================================
  // MULTI-BAND SPECTRAL-ACOUSTIC ONSET DETECTION ENGINE
  // ====================================================================
  var ONSET_THRESHOLD = 0.032;
  var MIN_DISTANCE_MS = 42; // Fast 42ms min distance: accurately captures 16th/32nd notes and rolls
  var NOISE_MULTIPLIER = 2.0;
  var ATTACK_WINDOW_MS = 16;

  // 1. Fast-attack, cycle-smoothed envelopes for each acoustic band
  var smoothEnv = new Float32Array(sampleCount);
  var smoothLow = new Float32Array(sampleCount);
  var smoothMid = new Float32Array(sampleCount);
  var smoothHigh = new Float32Array(sampleCount);

  var envDecay = Math.exp(-1 / Math.max(1, rate * 0.020));
  var curEnv = 0, curLow = 0, curMid = 0, curHigh = 0;

  for (var ei = 0; ei < sampleCount; ei++) {
    curEnv = envelope[ei] > curEnv ? envelope[ei] : curEnv * envDecay;
    curLow = lowProfile[ei] > curLow ? lowProfile[ei] : curLow * envDecay;
    curMid = midProfile[ei] > curMid ? midProfile[ei] : curMid * envDecay;
    curHigh = highProfile[ei] > curHigh ? highProfile[ei] : curHigh * envDecay;

    smoothEnv[ei] = curEnv;
    smoothLow[ei] = curLow;
    smoothMid[ei] = curMid;
    smoothHigh[ei] = curHigh;
  }

  // 2. Multi-Band Adaptive Decay Trackers (detects jumps above tail decay in Low, Mid, High, and Texture)
  var globalPeak = Math.max(0.001, percentile(envelope, 0.98));
  var lowPeak = Math.max(0.001, percentile(Array.from(smoothLow), 0.98));
  var midPeak = Math.max(0.001, percentile(Array.from(smoothMid), 0.98));
  var highPeak = Math.max(0.001, percentile(Array.from(smoothHigh), 0.98));
  var texPeak = Math.max(0.001, percentile(textureProfile.length ? textureProfile : [1], 0.95));

  var noiseFloor = percentile(envelope, 0.20);
  var minAudible = Math.max(0.010, noiseFloor * NOISE_MULTIPLIER);
  var minDistancePeaks = Math.max(1, Math.round(rate * (MIN_DISTANCE_MS / 1000)));

  var trackerDecay = Math.exp(-1 / Math.max(1, rate * 0.09)); // ~90ms decay tracker
  var trackerEnv = 0, trackerLow = 0, trackerMid = 0, trackerHigh = 0, trackerTex = 0;
  var novelty = new Float32Array(sampleCount);

  for (var ni = 0; ni < sampleCount; ni++) {
    var vEnv = smoothEnv[ni];
    var vLow = smoothLow[ni];
    var vMid = smoothMid[ni];
    var vHigh = smoothHigh[ni];
    var vTex = textureProfile[ni] || 0;

    var jumpEnv = Math.max(0, vEnv - trackerEnv) / globalPeak;
    var jumpLow = Math.max(0, vLow - trackerLow) / lowPeak;
    var jumpMid = Math.max(0, vMid - trackerMid) / midPeak;
    var jumpHigh = Math.max(0, vHigh - trackerHigh) / highPeak;
    var jumpTex = Math.max(0, vTex - trackerTex) / texPeak;

    // Multi-band fusion: Kicks trigger jumpLow, Snares trigger jumpMid+jumpTex, Hats trigger jumpHigh+jumpTex
    novelty[ni] = 0.30 * jumpEnv + 0.30 * jumpLow + 0.25 * jumpMid + 0.25 * jumpHigh + 0.15 * jumpTex;

    trackerEnv = vEnv > trackerEnv ? vEnv : trackerEnv * trackerDecay;
    trackerLow = vLow > trackerLow ? vLow : trackerLow * trackerDecay;
    trackerMid = vMid > trackerMid ? vMid : trackerMid * trackerDecay;
    trackerHigh = vHigh > trackerHigh ? vHigh : trackerHigh * trackerDecay;
    trackerTex = vTex > trackerTex ? vTex : trackerTex * trackerDecay;
  }

  // 3. Peak-pick onsets where multi-band novelty exceeds threshold
  var onsets = [];
  for (var oi = 1; oi < sampleCount - 1; oi++) {
    var v = novelty[oi];
    if (v >= ONSET_THRESHOLD && v >= novelty[oi - 1] && v > novelty[oi + 1]) {
      // Find the exact pre-attack valley before this rise
      var valley = oi;
      var lookback = Math.max(1, Math.round(rate * (ATTACK_WINDOW_MS / 1000) * 1.5));
      var minV = envelope[oi];
      for (var b = oi; b >= Math.max(0, oi - lookback); b--) {
        if (envelope[b] <= minV) {
          minV = envelope[b];
          valley = b;
        }
      }

      // Check audibility immediately after onset
      var peakAfter = 0;
      var checkSpan = Math.min(sampleCount, valley + Math.max(3, Math.round(rate * 0.045)));
      for (var c = valley; c < checkSpan; c++) {
        if (envelope[c] > peakAfter) peakAfter = envelope[c];
      }
      if (peakAfter < minAudible) continue;

      // Spacing check
      if (onsets.length && (valley - onsets[onsets.length - 1].pos < minDistancePeaks)) {
        if (v > onsets[onsets.length - 1].strength) {
          onsets[onsets.length - 1] = { pos: valley, strength: v, peak: peakAfter };
        }
        continue;
      }

      onsets.push({ pos: valley, strength: v, peak: peakAfter });
    }
  }

  // Tempo-snap for Model II if enabled
  if (tempo && tempo.confidence >= .18 && tempo.score >= .28) {
    onsets = snapOnsetsToTempo(onsets, tempo, rate, minDistancePeaks);
  }

  // 4. Build Contiguous Slices (onset to onset)
  var starts = onsets.length ? onsets : [{ pos: 0, strength: 1, peak: globalPeak }];
  if (starts.length && starts[0].pos <= Math.round(rate * 0.035)) starts[0].pos = 0;

  var slices = [];
  for (var s = 0; s < starts.length; s++) {
    var from = starts[s].pos;
    var to = (s + 1 < starts.length) ? starts[s + 1].pos : sampleCount;
    if (to <= from) continue;

    var ATTACK_SEARCH_MS = 16;
    var attackSearchSamples = Math.max(2, Math.round(rate * (ATTACK_SEARCH_MS / 1000)));

    var eSum = 0, maxP = 0, peakPos = from, earlyPeak = 0, earlyPeakPos = from;
    var lowSum = 0, midSum = 0, highSum = 0, lowMax = 0, midMax = 0, highMax = 0;
    var texSum = 0, cnt = 0;

    for (var p = from; p < to; p++) {
      var amp = envelope[p];
      var lp = lowProfile[p] || 0;
      var mp = midProfile[p] || 0;
      var hp = highProfile[p] || 0;

      eSum += amp * amp;
      lowSum += lp * lp;
      midSum += mp * mp;
      highSum += hp * hp;

      if (amp > maxP) { maxP = amp; peakPos = p; }
      if (lp > lowMax) lowMax = lp;
      if (mp > midMax) midMax = mp;
      if (hp > highMax) highMax = hp;

      if (p - from <= attackSearchSamples && amp > earlyPeak) {
        earlyPeak = amp;
        earlyPeakPos = p;
      }
      texSum += Math.max(0, +textureProfile[p] || 0);
      cnt++;
    }

    var rms = Math.sqrt(eSum / Math.max(1, cnt));
    var lowRms = Math.sqrt(lowSum / Math.max(1, cnt));
    var midRms = Math.sqrt(midSum / Math.max(1, cnt));
    var highRms = Math.sqrt(highSum / Math.max(1, cnt));
    var totalBand = lowRms + midRms + highRms + 0.000001;

    var riseSamples = earlyPeakPos - from;
    var attackTimeSec = riseSamples / Math.max(1, rate);
    var crestFactor = maxP / Math.max(0.0001, rms);

    // Acoustic decay time (time for sound to decay to 25% of peak)
    var decayThresh = maxP * 0.25;
    var decaySamples = 0;
    for (var d = peakPos; d < to; d++) {
      if (envelope[d] < decayThresh) break;
      decaySamples++;
    }
    var decayTimeSec = decaySamples / Math.max(1, rate);

    slices.push({
      start: from,
      end: to,
      peak: maxP,
      energy: rms,
      lowEnergy: lowRms,
      midEnergy: midRms,
      highEnergy: highRms,
      lowRatio: lowRms / totalBand,
      midRatio: midRms / totalBand,
      highRatio: highRms / totalBand,
      peakLow: lowMax,
      peakMid: midMax,
      peakHigh: highMax,
      onset: starts[s].strength,
      brightness: texSum / Math.max(1, cnt),
      durationSeconds: (to - from) / Math.max(1, rate),
      attackTime: attackTimeSec,
      decayTime: decayTimeSec,
      crestFactor: crestFactor,
      grade: null
    });
  }

  // 5. A / B / C Character Classification (Kick / Snare-Perc / Hat-Hiss Engine)
  if (slices.length > 0) {
    var normP = normaliseMax(slices.map(function (s) { return s.peak; }));
    var normE = normaliseMax(slices.map(function (s) { return s.energy; }));
    var normLowRatio = normaliseMax(slices.map(function (s) { return s.lowRatio; }));
    var normMidRatio = normaliseMax(slices.map(function (s) { return s.midRatio; }));
    var normHighRatio = normaliseMax(slices.map(function (s) { return s.highRatio; }));
    var normPeakLow = normaliseMax(slices.map(function (s) { return s.peakLow; }));
    var normPeakMid = normaliseMax(slices.map(function (s) { return s.peakMid; }));
    var normPeakHigh = normaliseMax(slices.map(function (s) { return s.peakHigh; }));
    var normBrightness = normaliseMax(slices.map(function (s) { return s.brightness; }));
    var normSustain = normaliseMax(slices.map(function (s) { return s.decayTime; }));
    var normAtk = normaliseMax(slices.map(function (s) { return 1 / (s.attackTime + 0.005); }));
    var normCrest = normaliseMax(slices.map(function (s) { return s.crestFactor; }));

    slices.forEach(function (slice, idx) {
      // A -> Kick / Sub / Bass Thump (high low-band ratio, deep low-band peak, low zero-crossings)
      var scoreA = 0.40 * normLowRatio[idx] + 0.25 * normPeakLow[idx] + 0.20 * normAtk[idx] + 0.15 * (1 - normBrightness[idx]);

      // B -> Snare / Clap / Percussion / Body (strong mid-band energy, punchy crest factor, balanced presence)
      var scoreB = 0.35 * normMidRatio[idx] + 0.25 * normPeakMid[idx] + 0.25 * normCrest[idx] + 0.15 * (1 - Math.abs(normBrightness[idx] - 0.45) * 2);

      // C -> Hats / Shakers / Cymbals / Top-end Sizzle (high-frequency ratio, high texture & zero-crossings, low bass)
      var scoreC = 0.45 * normHighRatio[idx] + 0.35 * normBrightness[idx] + 0.20 * (1 - normLowRatio[idx]);

      slice.classScores = { A: scoreA, B: scoreB, C: scoreC };

      var sorted = ['A', 'B', 'C'].sort(function (a, b) { return slice.classScores[b] - slice.classScores[a]; });
      slice.grade = sorted[0];
    });
  }

  state.slices = slices;
  state.sliceHistory = [null, null, null, null];
  state.activeHistoryId = null;
  state.pendingFixed = null;
  state.pendingMemoryPattern = null;
  state.slicePinned = { A: false, B: false, C: false };
  state.sliceUndo = [];
  renderMemorySaveButton();
  state.fixed = selectFixed();
  if (state.pendingProjectRestore) {
    restoreProjectState(state.pendingProjectRestore);
    return;
  }
  renderHistoryPanel();
  renderCircular();
  renderSequencer();
  renderCutEditor();
  var tempoStatus = tempo && tempo.confidence >= .18 && tempo.score >= .28 ? ' at ' + tempo.bpm + ' BPM' : '';
  setStatus(slices.length ? 'Sample sliced into ' + slices.length + ' parts.' + tempoStatus : 'No transient slices found.');
  syncAllFxParameters();
  syncNativeSequencer();
}

function circularRadii(raw, sampleCount, duration) {
  var points = 560;
  var values = [];
  for (var i = 0; i < points; i++) {
    var index = Math.min(sampleCount - 1, Math.floor(i / points * sampleCount));
    var amplitude = Math.max(Math.abs(+raw[index * 2] || 0), Math.abs(+raw[index * 2 + 1] || 0));
    values.push(Math.log(1 + amplitude * 12) / Math.log(13));
  }
  var smoothRadius = duration > 30 ? 2 : duration > 10 ? 1 : 0;
  var smoothed = [];
  for (var point = 0; point < points; point++) {
    var sum = 0;
    var weight = 0;
    for (var offset = -smoothRadius; offset <= smoothRadius; offset++) {
      var currentWeight = smoothRadius + 1 - Math.abs(offset);
      sum += values[(point + offset + points) % points] * currentWeight;
      weight += currentWeight;
    }
    smoothed.push(115 + sum / weight * (duration > 10 ? 25 : 29));
  }
  return smoothed;
}

function circularPath(radii, from, to) {
  var points = radii.length;
  var start = Math.max(0, Math.floor(from * points));
  var end = Math.min(points, Math.ceil(to * points));
  var path = '';
  for (var i = start; i <= end; i++) {
    var ratio = i / points;
    var radius = radii[i % points];
    var angle = ratio * Math.PI * 2 - Math.PI / 2;
    var x = 205 + Math.cos(angle) * radius;
    var y = 205 + Math.sin(angle) * radius;
    path += (i === start ? 'M' : 'L') + x.toFixed(2) + ' ' + y.toFixed(2) + ' ';
  }
  return path;
}

function selectedSliceWaveform(raw, sampleCount, item, startDegrees, endDegrees, completion, pulseState) {
  if (!item || !item.slice) return null;
  var slice = item.slice;
  var points = 140;
  var amplitudes = [];
  var span = Math.max(1, slice.end - slice.start - 1);

  for (var i = 0; i <= points; i++) {
    var position = slice.start + i / points * span;
    var left = Math.max(0, Math.min(sampleCount - 1, Math.floor(position)));
    var right = Math.min(sampleCount - 1, left + 1);
    var mix = position - left;
    var first = Math.max(Math.abs(+raw[left * 2] || 0), Math.abs(+raw[left * 2 + 1] || 0));
    var second = Math.max(Math.abs(+raw[right * 2] || 0), Math.abs(+raw[right * 2 + 1] || 0));
    amplitudes.push(first + (second - first) * mix);
  }

  var smoothed = amplitudes.map(function (value, point) {
    var previous = amplitudes[Math.max(0, point - 1)];
    var next = amplitudes[Math.min(points, point + 1)];
    return value * 0.76 + previous * 0.12 + next * 0.12;
  });

  // Compact radial waveform ribbon with a light, fast-attack elastic tube pulse
  // tuned for short 1/16 - 1/4 rhythmic hits, including smooth follow-through decay.
  var reference = Math.max(0.00001, percentile(smoothed, 0.92));
  var endPoint = Math.max(1, Math.min(points, Math.ceil(points * (completion === undefined ? 1 : completion))));
  var hasPulse = !!(pulseState && pulseState.energy > 0.004);
  var pulsePos = hasPulse ? pulseState.pos : 0;
  var pulseAmp = 0;
  if (hasPulse) {
    var settle = pulseState.active
      ? 1.0
      : (1.0 + 0.14 * Math.sin(pulseState.age * 24) * Math.exp(-pulseState.age * 8));
    pulseAmp = pulseState.energy * settle;
  }

  function pointAt(pathIndex, contour) {
    var ratio = pathIndex / points;
    var angle = (startDegrees + (endDegrees - startDegrees) * ratio) * Math.PI / 180;
    var level = Math.max(0, Math.min(1, (smoothed[pathIndex] / reference - 0.02) / 0.98));
    var edge = Math.max(0, Math.min(1, ratio / 0.1, (1 - ratio) / 0.1));
    edge = edge * edge * (3 - 2 * edge);
    var halfWidth = (0.6 + Math.pow(level, 0.78) * 9.4) * edge;
    var centerRadius = 181;

    if (hasPulse) {
      var dist = ratio - pulsePos;
      // Soft, quick-reading asymmetric bulge suited for 100-400ms hits
      var sigma = dist >= 0 ? 0.085 : 0.145;
      var bolus = Math.exp(-(dist * dist) / (2 * sigma * sigma)) * pulseAmp;
      halfWidth += bolus * (3.1 + level * 3.3) * edge;
      centerRadius += bolus * (2.1 + level * 1.4) * edge;
    }

    var radius = centerRadius + halfWidth * contour;
    return [(205 + Math.cos(angle) * radius).toFixed(2), (205 + Math.sin(angle) * radius).toFixed(2)];
  }

  var body = '';
  for (var outer = 0; outer <= endPoint; outer++) {
    var outerPoint = pointAt(outer, 1);
    body += (outer ? 'L' : 'M') + outerPoint[0] + ' ' + outerPoint[1] + ' ';
  }
  for (var inner = endPoint; inner >= 0; inner--) {
    var innerPoint = pointAt(inner, -1);
    body += 'L' + innerPoint[0] + ' ' + innerPoint[1] + ' ';
  }
  body += 'Z';

  return { body: body };
}

var themeColourCache = {};
function invalidateThemeColourCache() {
  themeColourCache = {};
  if (typeof orbitalSvgCache !== 'undefined') orbitalSvgCache.themeDirty = true;
}

function themeColour(name, fallback) {
  if (Object.prototype.hasOwnProperty.call(themeColourCache, name)) {
    return themeColourCache[name] || fallback;
  }
  var value = getComputedStyle(document.documentElement).getPropertyValue(name).trim();
  themeColourCache[name] = value;
  return value || fallback;
}

var outerGrainTextureCache = {};
function outerGrainTexture(waveColour) {
  var key = String(waveColour || '#cc7722').trim().toLowerCase();
  if (outerGrainTextureCache[key]) return outerGrainTextureCache[key];

  var m = key.match(/^#([0-9a-f]{6})$/i);
  var r0 = m ? parseInt(m[1].slice(0, 2), 16) : 204;
  var g0 = m ? parseInt(m[1].slice(2, 4), 16) : 119;
  var b0 = m ? parseInt(m[1].slice(4, 6), 16) : 34;

  // Same-hue subtle tonal poles (deeper shade + brighter tint of the waveform color itself, never black/white pepper)
  var dr = Math.round(r0 * 0.56), dg = Math.round(g0 * 0.56), db = Math.round(b0 * 0.56);
  var lr = Math.round(r0 + (255 - r0) * 0.44), lg = Math.round(g0 + (255 - g0) * 0.44), lb = Math.round(b0 + (255 - b0) * 0.44);

  // High-resolution 512x512 crisp tonal micro-grain (mapped 2x dense into 256x256 tile, cached once per palette)
  var size = 512;
  var texture = document.createElement('canvas');
  texture.width = texture.height = size;
  var ctx = texture.getContext('2d', { alpha: true });
  var imgData = ctx.createImageData(size, size);
  var buf32 = new Uint32Array(imgData.data.buffer);

  var testBuf = new ArrayBuffer(4);
  new Uint32Array(testBuf)[0] = 0x01020304;
  var isLittleEndian = new Uint8Array(testBuf)[0] === 0x04;
  var darkRGB = isLittleEndian ? ((db << 16) | (dg << 8) | dr) : ((dr << 24) | (dg << 16) | (db << 8));
  var lightRGB = isLittleEndian ? ((lb << 16) | (lg << 8) | lr) : ((lr << 24) | (lg << 16) | (lb << 8));

  var s = 0x6d2b79f5;
  var total = size * size;
  for (var i = 0; i < total; i++) {
    s ^= s << 13;
    s ^= s >>> 17;
    s ^= s << 5;
    var u = (s >>> 0) / 4294967296;
    var h = Math.imul(s ^ (s >>> 16), 0x45d9f3b) >>> 0;
    var bite = (h & 255) / 255;

    if (u < 0.34) {
      var da = Math.round(28 + bite * 64);
      buf32[i] = isLittleEndian ? ((da << 24) | darkRGB) : (darkRGB | da);
    } else if (u > 0.68) {
      var la = Math.round(22 + bite * 54);
      buf32[i] = isLittleEndian ? ((la << 24) | lightRGB) : (lightRGB | la);
    } else {
      buf32[i] = 0;
    }
  }
  ctx.putImageData(imgData, 0, 0);
  outerGrainTextureCache[key] = texture.toDataURL('image/png');
  return outerGrainTextureCache[key];
}

var slicePulseEngine = {
  lastTime: 0,
  slices: {
    A: { pos: 0, vel: 0, energy: 0, age: 0, active: false, lastProgress: 0, refreshStart: 0, refreshDur: 260 },
    B: { pos: 0, vel: 0, energy: 0, age: 0, active: false, lastProgress: 0, refreshStart: 0, refreshDur: 260 },
    C: { pos: 0, vel: 0, energy: 0, age: 0, active: false, lastProgress: 0, refreshStart: 0, refreshDur: 260 }
  }
};

function triggerSliceRefreshWave(grades) {
  var list = Array.isArray(grades) ? grades : ['A', 'B', 'C'];
  var base = performance.now();
  list.forEach(function (grade, idx) {
    var s = slicePulseEngine.slices[grade];
    if (!s) return;
    s.refreshStart = base + idx * 55;
    s.refreshDur = 260;
  });
  renderCircular();
}

function stepSlicePulses(now, playback, progress) {
  var dt = slicePulseEngine.lastTime ? Math.min(0.04, Math.max(0.004, (now - slicePulseEngine.lastTime) / 1000)) : 0.016;
  slicePulseEngine.lastTime = now;
  var activeSlot = (playback && progress > 0) ? playback.slot : null;
  var anyAlive = false;
  ['A', 'B', 'C'].forEach(function (grade) {
    var s = slicePulseEngine.slices[grade];
    if (s.refreshStart > 0) {
      var elapsed = now - s.refreshStart;
      if (elapsed < 0) {
        anyAlive = true;
      } else if (elapsed < s.refreshDur) {
        var t = elapsed / s.refreshDur;
        s.pos = 1 - Math.pow(1 - t, 1.35);
        s.vel = 0;
        s.energy = Math.pow(Math.sin(Math.PI * t), 0.65) * 1.22;
        s.age = 0;
        s.active = true;
        anyAlive = true;
        return;
      } else {
        s.refreshStart = 0;
        s.energy = 0;
        s.vel = 0;
        s.active = false;
      }
    }
    if (activeSlot === grade) {
      var retriggered = !s.active || (progress < s.lastProgress - 0.08);
      if (retriggered) {
        s.pos = progress;
        s.vel = 1.65;
        s.age = 0;
        s.active = true;
      } else {
        var instVel = (progress - s.pos) / dt;
        var clampedVel = Math.max(-4.5, Math.min(4.5, instVel));
        s.vel = s.vel * 0.72 + clampedVel * 0.28;
        s.pos += (progress - s.pos) * Math.min(1, dt * 32);
      }
      s.energy += (1 - s.energy) * Math.min(1, dt * 38);
      s.lastProgress = progress;
      anyAlive = true;
    } else {
      if (s.active) {
        s.active = false;
        s.age = 0;
      }
      if (s.energy > 0.004) {
        // Elastic follow-through: momentum coasts smoothly forward while energy decays
        s.pos = Math.max(0, Math.min(1, s.pos + s.vel * dt));
        s.vel *= Math.exp(-dt * 8.5);
        s.energy *= Math.exp(-dt / 0.13);
        s.age += dt;
        if (s.energy < 0.004) {
          s.energy = 0;
          s.vel = 0;
        } else {
          anyAlive = true;
        }
      }
    }
  });
  return anyAlive;
}

var orbitalSvgCache = {
  ready: false,
  themeDirty: true,
  centerDataRef: null,
  lastSliceKey: { A: '', B: '', C: '' },
  lastSlicePulsing: { A: false, B: false, C: false },
  lastSlicePlaying: { A: false, B: false, C: false },
  nodes: null
};

function ensureOrbitalSvgDom() {
  if (orbitalSvgCache.ready && orbitalSvgCache.nodes && canvas.contains(orbitalSvgCache.nodes.centerPath)) {
    return orbitalSvgCache.nodes;
  }
  canvas.innerHTML =
    '<defs><pattern id="outerWaveGrain" width="256" height="256" patternUnits="userSpaceOnUse">'
    + '<image id="outerWaveGrainImg" href="" width="256" height="256" preserveAspectRatio="none" style="image-rendering:-webkit-optimize-contrast;image-rendering:pixelated"/>'
    + '</pattern></defs>'
    + '<path id="sliceBodyA" class="slice-selectable" data-slice-grade="A" role="button" tabindex="0" aria-label="Edit A slice" d="" fill-opacity=".75"/>'
    + '<path id="sliceTexA" class="slice-texture" d="" fill="url(#outerWaveGrain)" fill-opacity=".55" stroke="none"/>'
    + '<path id="slicePlayA" class="slice-playback" d="" fill-opacity=".92" stroke="none"/>'
    + '<path id="sliceBodyB" class="slice-selectable" data-slice-grade="B" role="button" tabindex="0" aria-label="Edit B slice" d="" fill-opacity=".75"/>'
    + '<path id="sliceTexB" class="slice-texture" d="" fill="url(#outerWaveGrain)" fill-opacity=".55" stroke="none"/>'
    + '<path id="slicePlayB" class="slice-playback" d="" fill-opacity=".92" stroke="none"/>'
    + '<path id="sliceBodyC" class="slice-selectable" data-slice-grade="C" role="button" tabindex="0" aria-label="Edit C slice" d="" fill-opacity=".75"/>'
    + '<path id="sliceTexC" class="slice-texture" d="" fill="url(#outerWaveGrain)" fill-opacity=".55" stroke="none"/>'
    + '<path id="slicePlayC" class="slice-playback" d="" fill-opacity=".92" stroke="none"/>'
    + '<circle id="centerGuideRing" cx="205" cy="205" r="115" fill="none" stroke-width="0.75" stroke-dasharray="1.5 5" stroke-opacity=".22"/>'
    + '<path id="centerWavePath" d="" fill-opacity=".03" stroke-width="1.35" stroke-linejoin="round"/>';

  orbitalSvgCache.nodes = {
    grainImg: $('outerWaveGrainImg'),
    guideRing: $('centerGuideRing'),
    centerPath: $('centerWavePath'),
    slices: {
      A: { body: $('sliceBodyA'), tex: $('sliceTexA'), play: $('slicePlayA') },
      B: { body: $('sliceBodyB'), tex: $('sliceTexB'), play: $('slicePlayB') },
      C: { body: $('sliceBodyC'), tex: $('sliceTexC'), play: $('slicePlayC') }
    }
  };
  orbitalSvgCache.ready = true;
  orbitalSvgCache.themeDirty = true;
  orbitalSvgCache.centerDataRef = null;
  orbitalSvgCache.lastSliceKey = { A: '', B: '', C: '' };
  orbitalSvgCache.lastSlicePulsing = { A: false, B: false, C: false };
  orbitalSvgCache.lastSlicePlaying = { A: false, B: false, C: false };
  return orbitalSvgCache.nodes;
}

function renderCircular() {
  if (!state.data) return;
  var raw = waveformPeaks(state.data);
  var sampleCount = Math.floor(raw.length / 2);
  if (sampleCount < 2) {
    orbitalSvgCache.ready = false;
    orbitalSvgCache.centerDataRef = null;
    canvas.innerHTML = '<circle cx="205" cy="205" r="115" fill="none" stroke="' + themeColour('--muted', '#5f2020') + '" stroke-width="0.75" stroke-dasharray="1.5 5" stroke-opacity=".3"/>';
    return;
  }

  var nodes = ensureOrbitalSvgDom();

  if (orbitalSvgCache.themeDirty) {
    var waveA = themeColour('--wave-a', '#ff6666');
    var waveB = themeColour('--wave-b', '#d94a4a');
    var waveC = themeColour('--wave-c', '#a93838');
    var playhead = themeColour('--playhead', '#d8ff45');
    var muted = themeColour('--muted', '#5f2020');
    var accent = themeColour('--accent', '#ff4a4a');
    var grainUrl = outerGrainTexture(waveA);
    nodes.grainImg.setAttribute('href', grainUrl);
    nodes.grainImg.setAttributeNS('http://www.w3.org/1999/xlink', 'xlink:href', grainUrl);
    nodes.slices.A.body.setAttribute('fill', waveA);
    nodes.slices.B.body.setAttribute('fill', waveB);
    nodes.slices.C.body.setAttribute('fill', waveC);
    nodes.slices.A.play.setAttribute('fill', playhead);
    nodes.slices.B.play.setAttribute('fill', playhead);
    nodes.slices.C.play.setAttribute('fill', playhead);
    nodes.guideRing.setAttribute('stroke', muted);
    nodes.centerPath.setAttribute('fill', accent);
    nodes.centerPath.setAttribute('stroke', muted);
    orbitalSvgCache.themeDirty = false;
  }

  if (orbitalSvgCache.centerDataRef !== state.data) {
    var duration = state.data.duration || 0;
    var radii = circularRadii(raw, sampleCount, duration);
    nodes.centerPath.setAttribute('d', circularPath(radii, 0, 1) + 'Z');
    orbitalSvgCache.centerDataRef = state.data;
    orbitalSvgCache.lastSliceKey = { A: '', B: '', C: '' };
  }

  var now = performance.now();
  var playback = state.playback;
  var progress = playback ? (Number.isFinite(playback.nativeProgress)
    ? Math.max(0, Math.min(1, playback.nativeProgress))
    : Math.min(1, (now - playback.started) / playback.duration)) : 0;
  var pulsesAlive = stepSlicePulses(now, playback, progress);

  var sectors = { A: [-150, -50], B: [-30, 70], C: [90, 190] };
  ['A', 'B', 'C'].forEach(function (grade) {
    var sector = sectors[grade];
    var item = state.fixed[grade];
    var sliceNodes = nodes.slices[grade];
    var pulseState = slicePulseEngine.slices[grade];
    var isPulsing = !!(pulseState && pulseState.energy > 0.004);
    var isPlayingGrade = !!(playback && playback.slot === grade && progress > 0);
    var sliceKey = item && item.slice ? (item.slice.start + ':' + item.slice.end) : 'none';

    // Recompute static slice body ONLY if slice changed, is pulsing, or just finished pulsing
    if (orbitalSvgCache.lastSliceKey[grade] !== sliceKey || isPulsing || orbitalSvgCache.lastSlicePulsing[grade]) {
      var waveform = selectedSliceWaveform(raw, sampleCount, item, sector[0], sector[1], 1, pulseState);
      var bodyD = waveform ? waveform.body : '';
      sliceNodes.body.setAttribute('d', bodyD);
      sliceNodes.tex.setAttribute('d', bodyD);
      orbitalSvgCache.lastSliceKey[grade] = sliceKey;
      orbitalSvgCache.lastSlicePulsing[grade] = isPulsing;
    }

    if (item && item.slice && isPlayingGrade) {
      var active = selectedSliceWaveform(raw, sampleCount, item, sector[0], sector[1], progress, pulseState);
      sliceNodes.play.setAttribute('d', active ? active.body : '');
      orbitalSvgCache.lastSlicePlaying[grade] = true;
    } else if (orbitalSvgCache.lastSlicePlaying[grade]) {
      sliceNodes.play.setAttribute('d', '');
      orbitalSvgCache.lastSlicePlaying[grade] = false;
    }
  });

  if (playback && !Number.isFinite(playback.nativeProgress) && progress >= 1) {
    state.playback = null;
  }
  if (pulsesAlive || (playback && !Number.isFinite(playback.nativeProgress) && progress < 1)) {
    cancelAnimationFrame(state.animation);
    state.animation = requestAnimationFrame(renderCircular);
  } else {
    slicePulseEngine.lastTime = 0;
  }
}

window.updateVoicePlayheads = function (voices) {
  var nativeVoice = Array.isArray(voices) ? voices.filter(function (voice) { return voice && voice.native; })[0] : null;
  if (!nativeVoice) {
    if (state.playback && Number.isFinite(state.playback.nativeProgress)) {
      state.playback = null;
      renderCircular();
    }
    return;
  }
  var start = Number(nativeVoice.start) || 0;
  var end = Math.max(start + .000001, Number(nativeVoice.end) || 1);
  var position = Number(nativeVoice.position) || start;
  var progress = nativeVoice.reverse ? (end - position) / (end - start) : (position - start) / (end - start);
  state.playback = { slot: nativeVoice.slot || null, nativeProgress: Math.max(0, Math.min(1, progress)) };
  renderCircular();
};

function cutViewRange() {
  var width = 1 / Math.max(1, state.cutEditor.zoom);
  var start = Math.max(0, Math.min(1 - width, state.cutEditor.center - width / 2));
  return { start: start, end: start + width, width: width };
}

function setCutGrade(grade) {
  if (['A','B','C'].indexOf(grade) < 0) return;
  state.cutEditor.grade = grade;
  renderCutEditor();
}

function renderCutEditor() {
  if (!state.cutEditor.open || !state.data) return;
  var svg = $('cutWaveform');
  var raw = waveformPeaks(state.data);
  var count = Math.floor(raw.length / 2);
  if (!count) return;
  var view = cutViewRange();
  var bounds = $('cutViewport').getBoundingClientRect();
  var width = Math.max(320, Math.round(bounds.width));
  var height = Math.max(150, Math.round(bounds.height));
  var middle = height / 2, amplitude = height * .41;
  svg.setAttribute('viewBox', '0 0 ' + width + ' ' + height);
  var top = [], bottom = [];
  var columns = Math.max(320, width);
  for (var column = 0; column <= columns; column++) {
    var bucketStart = Math.max(0, Math.min(count - 1, Math.floor((view.start + column / columns * view.width) * count)));
    var bucketEnd = Math.max(bucketStart + 1, Math.min(count, Math.ceil((view.start + (column + 1) / columns * view.width) * count)));
    var minimum = 1, maximum = -1;
    for (var bucket = bucketStart; bucket < bucketEnd; bucket++) {
      minimum = Math.min(minimum, Math.max(-1, +raw[bucket * 2] || 0));
      maximum = Math.max(maximum, Math.min(1, +raw[bucket * 2 + 1] || 0));
    }
    var x = column / columns * width;
    top.push(x.toFixed(2) + ',' + (middle - maximum * amplitude).toFixed(2));
    bottom.push(x.toFixed(2) + ',' + (middle - minimum * amplitude).toFixed(2));
  }
  var waveformPoints = top.concat(bottom.reverse()).join(' ');
  var html = '<line class="cut-wave-zero" x1="0" y1="' + middle + '" x2="' + width + '" y2="' + middle + '"/>'
    + '<polygon class="cut-wave-body" points="' + waveformPoints + '"/>';

  ['A','B','C'].forEach(function (grade) {
    var item = state.fixed[grade];
    if (!item) return;
    var startRatio = item.slice.start / count, endRatio = item.slice.end / count;
    var x1 = (startRatio - view.start) / view.width * width;
    var x2 = (endRatio - view.start) / view.width * width;
    if (x2 < 0 || x1 > width) return;
    x1 = Math.max(0, Math.min(width, x1)); x2 = Math.max(0, Math.min(width, x2));
    var lower = grade.toLowerCase(), active = grade === state.cutEditor.grade ? ' active' : '';
    html += '<defs><clipPath id="cutClip' + grade + '"><rect x="' + x1 + '" y="0" width="' + Math.max(1, x2 - x1) + '" height="' + height + '"/></clipPath></defs>'
      + '<rect class="cut-range ' + lower + active + '" data-cut-range="' + grade + '" x="' + x1 + '" y="0" width="' + Math.max(1, x2 - x1) + '" height="' + height + '"/>'
      + '<polygon class="cut-range-wave ' + lower + '" clip-path="url(#cutClip' + grade + ')" points="' + waveformPoints + '"/>'
      + '<line class="cut-boundary ' + lower + '" data-cut-handle="start" data-cut-grade="' + grade + '" x1="' + x1 + '" y1="0" x2="' + x1 + '" y2="' + height + '"/>'
      + '<line class="cut-boundary ' + lower + '" data-cut-handle="end" data-cut-grade="' + grade + '" x1="' + x2 + '" y1="0" x2="' + x2 + '" y2="' + height + '"/>'
      + '<path class="cut-handle ' + lower + '" data-cut-handle="start" data-cut-grade="' + grade + '" d="M' + x1 + ' 0l10 0-10 10Z"/>'
      + '<path class="cut-handle ' + lower + '" data-cut-handle="end" data-cut-grade="' + grade + '" d="M' + x2 + ' ' + height + 'l-10 0 10-10Z"/>'
      + '<text class="cut-tag ' + lower + '" x="' + Math.min(width - 15, x1 + 7) + '" y="8">' + grade + '</text>';
  });
  svg.innerHTML = html;
  Array.prototype.forEach.call($('cutGradeSelect').querySelectorAll('[data-cut-grade]'), function (button) {
    button.classList.toggle('active', button.getAttribute('data-cut-grade') === state.cutEditor.grade);
  });
  var selected = state.fixed[state.cutEditor.grade];
  var duration = state.data.duration || 0;
  if (selected) {
    var badge = $('cutSelectionName');
    if (badge) {
      badge.textContent = state.cutEditor.grade;
      badge.className = 'cut-badge ' + state.cutEditor.grade.toLowerCase();
    }
    var startEl = $('cutStartReadout');
    if (startEl) startEl.textContent = Math.round(selected.slice.start / count * duration * 1000) + ' MS';
    var lenEl = $('cutLengthReadout');
    if (lenEl) lenEl.textContent = Math.round((selected.slice.end - selected.slice.start) / count * duration * 1000) + ' MS';
  }
}

function setCutEditor(open, grade) {
  state.cutEditor.open = open;
  if (grade) state.cutEditor.grade = grade;
  if (open) {
    var selected = state.fixed[state.cutEditor.grade];
    var count = Math.floor(waveformPeaks(state.data).length / 2);
    if (selected && count) {
      state.cutEditor.center = (selected.slice.start + selected.slice.end) / (2 * count);
      var sliceRatio = Math.max(0.0001, (selected.slice.end - selected.slice.start) / count);
      var maxAllowedZoom = Math.max(250, Math.min(3000, (state.data && state.data.duration ? state.data.duration * 30 : 1000)));
      state.cutEditor.zoom = Math.max(1, Math.min(maxAllowedZoom, 0.65 / sliceRatio));
    } else {
      state.cutEditor.zoom = Math.max(1, state.cutEditor.zoom);
    }
    renderCutEditor();
  } else {
    state.cutEditor.drag = null;
    syncNativeSequencer();
  }
  $('cutEditor').classList.toggle('open', open);
  $('cutEditorScrim').classList.toggle('open', open);
  $('cutEditor').setAttribute('aria-hidden', open ? 'false' : 'true');
  $('cutEditorScrim').setAttribute('aria-hidden', open ? 'false' : 'true');
}

function editCutBoundary(grade, edge, clientX) {
  var item = state.fixed[grade];
  if (!item || !state.data) return;
  var bounds = $('cutViewport').getBoundingClientRect();
  var view = cutViewRange();
  var ratio = view.start + Math.max(0, Math.min(1, (clientX - bounds.left) / Math.max(1, bounds.width))) * view.width;
  var count = Math.floor(waveformPeaks(state.data).length / 2);
  var position = Math.round(ratio * count);
  var minimumLength = Math.max(4, Math.round(count / Math.max(.001, state.data.duration || 1) * .08));
  item.slice = Object.assign({}, item.slice);
  if (edge === 'start') item.slice.start = Math.max(0, Math.min(item.slice.end - minimumLength, position));
  else item.slice.end = Math.min(count, Math.max(item.slice.start + minimumLength, position));
  renderCutEditor();
  renderCircular();
}

function moveCutRange(drag, clientX) {
  var item = state.fixed[drag.grade];
  if (!item || !state.data) return;
  var bounds = $('cutViewport').getBoundingClientRect();
  var count = Math.floor(waveformPeaks(state.data).length / 2);
  var delta = Math.round((clientX - drag.startX) / Math.max(1, bounds.width) * cutViewRange().width * count);
  var length = drag.end - drag.start;
  var nextStart = Math.max(0, Math.min(count - length, drag.start + delta));
  item.slice = Object.assign({}, item.slice, { start: nextStart, end: nextStart + length });
  renderCutEditor();
  renderCircular();
}

function previewCutSelection() {
  var item = state.fixed[state.cutEditor.grade];
  if (!item) return;
  emit('stopSlicePreview', {});
  previewRange(item.slice.start, item.slice.end, state.cutEditor.grade, null);
}

function effectsForStep(stepIndex) {
  var assignments = normaliseFxSteps(activePattern().fx);
  var rackName = assignments[stepIndex];
  if (!rackName || !state.fxRacks[rackName]) return null;
  var rack = state.fxRacks[rackName];
  var beatMs = 60000 / currentBpm();
  var delayMultipliers = [0.125, 0.1666667, 0.25, 0.3333333, 0.375, 0.5, 0.75, 1, 2];
  var autoPanDirection = Math.floor(stepIndex / 2) % 2 === 0 ? -1 : 1;
  return {
    distortAmount: rack.distortOn !== false ? rack.distortAmount : 0,
    distortTone: rack.distortTone,
    distortTypeV2: rack.distortTypeV2,
    delayAmount: rack.delayOn !== false ? rack.delayAmount : 0,
    delayFeedback: rack.delayFeedback,
    delayFilter: rack.delayFilter,
    delayPingPong: rack.delayPingPong,
    delayTimeMs: beatMs * (delayMultipliers[rack.delayTimeV2] || 0.5),
    panOffset: rack.autoPanOn !== false ? (rack.autoPanSpread * autoPanDirection) : 0,
    reverseOn: rack.reverseOn,
    reverseLength: rack.reverseLength,
    tapeStopOn: rack.tapeStopOn,
    tapeStopSpeed: rack.tapeStopSpeed,
    filterAmount: rack.filterOn !== false ? rack.filterAmount : 0,
    filterResonance: rack.filterResonance,
    filterType: rack.filterType,
    filterSlope: rack.filterSlope
  };
}

function previewRange(start, end, slot, effects) {
  var sampleCount = state.data && Math.floor(state.data.peaks.length / 2);
  if (!state.nodeId || !sampleCount || end <= start) return;
  state.playback = {
    start: start / sampleCount,
    end: end / sampleCount,
    slot: slot || null,
    started: performance.now(),
    duration: Math.max(40, (end - start) / sampleCount * (state.data.duration || 0) * 1000)
  };
  renderCircular();
  var payload = { nodeId: state.nodeId, start: start / sampleCount, end: end / sampleCount };
  if (effects) Object.keys(effects).forEach(function (key) { payload[key] = effects[key]; });
  emit('previewSlice', payload);
}

function preview(index, slot, endOverride, effects) {
  var slice = state.slices[index];
  if (!slice) return;
  previewRange(slice.start, Math.max(slice.end, endOverride || slice.end), slot || slice.grade, effects);
}

function slicesFor(grade) {
  return state.slices.map(function (slice, index) { return { slice: slice, index: index }; })
    .filter(function (item) { return item.slice.grade === grade; });
}

function choose(list) { return list.length ? list[Math.floor(Math.random() * list.length)] : null; }

function fallback(grade) {
  var direct = slicesFor(grade);
  if (direct.length) return { item: direct[0], note: '' };
  var choices = grade === 'A' ? slicesFor('B').concat(slicesFor('C'))
    : grade === 'C' ? slicesFor('B').concat(slicesFor('A'))
    : slicesFor('A').concat(slicesFor('C'));
  var item = choices[0] || null;
  return { item: item, note: item ? 'No ' + grade + ' slice; ' + item.slice.grade + ' slice ' + (item.index + 1) + ' used.' : 'No playable slice.' };
}

function doSlicesOverlap(s1, s2, minGapSamples) {
  if (!s1 || !s2) return false;
  var gap = minGapSamples || 0;
  var start1 = s1.start !== undefined ? s1.start : s1.slice ? s1.slice.start : 0;
  var end1   = s1.end !== undefined ? s1.end : s1.slice ? s1.slice.end : 0;
  var start2 = s2.start !== undefined ? s2.start : s2.slice ? s2.slice.start : 0;
  var end2   = s2.end !== undefined ? s2.end : s2.slice ? s2.slice.end : 0;
  return (start1 - gap < end2) && (start2 - gap < end1);
}

function sliceDistance(s1, s2) {
  if (!s1 || !s2) return 0;
  var start1 = s1.start !== undefined ? s1.start : s1.slice ? s1.slice.start : 0;
  var end1   = s1.end !== undefined ? s1.end : s1.slice ? s1.slice.end : 0;
  var start2 = s2.start !== undefined ? s2.start : s2.slice ? s2.slice.start : 0;
  var end2   = s2.end !== undefined ? s2.end : s2.slice ? s2.slice.end : 0;
  if (end1 <= start2) return start2 - end1;
  if (end2 <= start1) return start1 - end2;
  return 0;
}

function selectFixed() {
  var picks = {};
  var raw = state.data && state.data.peaks ? state.data.peaks : [];
  var sampleCount = Math.floor(raw.length / 2);
  var rate = sampleCount / Math.max(0.001, (state.data && state.data.duration) || 1);

  if (!state.slices || !state.slices.length) return { A: null, B: null, C: null };

  var slices = state.slices;
  var minSeparationSamples = Math.max(4, Math.round(rate * 0.035)); // At least ~35ms physical separation

  // 1. Pick candidate A (Best Kick / Sub / Bass Thump)
  var rankA = slices.map(function (s, i) {
    return { index: i, slice: s, score: (s.classScores && s.classScores.A) || 0 };
  }).sort(function (a, b) { return b.score - a.score; });
  var pickA = rankA[0];

  // 2. Pick candidate B (Best Snare / Percussion, strictly NON-OVERLAPPING with A)
  var nonOverlappingB = rankA.filter(function (item) {
    return item.index !== pickA.index && !doSlicesOverlap(item.slice, pickA.slice, minSeparationSamples);
  });

  if (!nonOverlappingB.length) {
    nonOverlappingB = rankA.filter(function (item) {
      return item.index !== pickA.index && !doSlicesOverlap(item.slice, pickA.slice, 0);
    });
  }

  var candidatePoolB = nonOverlappingB.length ? nonOverlappingB : rankA.filter(function (item) { return item.index !== pickA.index; });

  var rankB = (candidatePoolB.length ? candidatePoolB : [pickA]).map(function (item) {
    var rawScore = (item.slice.classScores && item.slice.classScores.B) || 0;
    var dist = sliceDistance(item.slice, pickA.slice) / Math.max(1, sampleCount);
    // Add spatial diversity bonus so B is picked from a distinct beat/region across the sample
    var score = rawScore + Math.min(0.35, dist * 0.5);
    return { index: item.index, slice: item.slice, score: score };
  }).sort(function (a, b) { return b.score - a.score; });
  var pickB = rankB[0] || (rankA[1] ? rankA[1] : pickA);

  // 3. Pick candidate C (Best Hat / Sizzle, strictly NON-OVERLAPPING with A and B)
  var nonOverlappingC = rankA.filter(function (item) {
    return item.index !== pickA.index && item.index !== pickB.index
      && !doSlicesOverlap(item.slice, pickA.slice, minSeparationSamples)
      && !doSlicesOverlap(item.slice, pickB.slice, minSeparationSamples);
  });

  if (!nonOverlappingC.length) {
    nonOverlappingC = rankA.filter(function (item) {
      return item.index !== pickA.index && item.index !== pickB.index
        && !doSlicesOverlap(item.slice, pickA.slice, 0)
        && !doSlicesOverlap(item.slice, pickB.slice, 0);
    });
  }

  var candidatePoolC = nonOverlappingC.length ? nonOverlappingC
    : rankA.filter(function (item) { return item.index !== pickA.index && item.index !== pickB.index; });

  var rankC = (candidatePoolC.length ? candidatePoolC : [pickA]).map(function (item) {
    var rawScore = (item.slice.classScores && item.slice.classScores.C) || 0;
    var distA = sliceDistance(item.slice, pickA.slice) / Math.max(1, sampleCount);
    var distB = sliceDistance(item.slice, pickB.slice) / Math.max(1, sampleCount);
    var score = rawScore + Math.min(0.35, Math.min(distA, distB) * 0.5);
    return { index: item.index, slice: item.slice, score: score };
  }).sort(function (a, b) { return b.score - a.score; });
  var pickC = rankC[0] || (rankB[1] ? rankB[1] : (rankA[2] ? rankA[2] : pickA));

  var candidates = { A: pickA, B: pickB, C: pickC };

  // Safely enforce minimum playback duration without invading neighboring slices
  ['A', 'B', 'C'].forEach(function (grade) {
    var c = candidates[grade];
    if (c && c.slice) {
      c.slice.grade = grade;
      var copied = { index: c.index, slice: Object.assign({}, c.slice) };
      var minSec = grade === 'A' ? 0.08 : grade === 'B' ? 0.08 : 0.05;
      var minSamples = Math.max(8, Math.round(rate * minSec));
      var currentLen = copied.slice.end - copied.slice.start;
      if (currentLen < minSamples) {
        var wantedEnd = copied.slice.start + minSamples;
        var otherPicks = Object.keys(candidates).filter(function (g) { return g !== grade && candidates[g]; })
                                                .map(function (g) { return candidates[g].slice; });
        for (var o = 0; o < otherPicks.length; o++) {
          var other = otherPicks[o];
          if (other && other.start > copied.slice.start && wantedEnd > other.start) {
            wantedEnd = other.start; // clamp to prevent overlap
          }
        }
        copied.slice.end = Math.min(sampleCount, Math.max(copied.slice.start + 4, wantedEnd));
      }
      picks[grade] = copied;
    } else {
      picks[grade] = null;
    }
  });

  return picks;
}

function cloneFixedSet(source) {
  source = source || {};
  var copy = {};
  ['A','B','C'].forEach(function (grade) {
    copy[grade] = source[grade] ? { index: source[grade].index, slice: Object.assign({}, source[grade].slice) } : null;
  });
  return copy;
}

function fixedSetToIndices(source) {
  source = source || {};
  var result = {};
  ['A','B','C'].forEach(function (grade) {
    result[grade] = source[grade] ? { index: source[grade].index, start: source[grade].slice.start, end: source[grade].slice.end } : null;
  });
  return result;
}

function fixedSetFromIndices(source) {
  source = source || {};
  var result = {};
  ['A','B','C'].forEach(function (grade) {
    var saved = source[grade];
    var index = Number(saved && typeof saved === 'object' ? saved.index : saved);
    if (Number.isInteger(index) && state.slices[index]) {
      var slice = Object.assign({}, state.slices[index]);
      if (saved && typeof saved === 'object') {
        slice.start = Math.max(0, Math.min(slice.end - 1, Number(saved.start)));
        slice.end = Math.max(slice.start + 1, Math.min(Math.floor(waveformPeaks(state.data).length / 2), Number(saved.end)));
      }
      result[grade] = { slice: slice, index: index };
    } else result[grade] = fallback(grade).item;
  });
  return result;
}

function nativeSequencerEvents(fixedOverride, patternOverride) {
  if (!state.data || !state.slices.length) return [];
  var sampleCount = Math.max(1, Math.floor(waveformPeaks(state.data).length / 2));
  var halfRatio = (60 / currentBpm() / 8) / Math.max(.001, state.data.duration || 0);
  var held = null;
  var events = [];
  var targetPattern = patternOverride || activePattern();
  var targetFixed = fixedOverride || state.fixed;
  targetPattern.steps.forEach(function (step, stepIndex) {
    var parts = stepParts(step);
    var rackShape = normaliseFxSteps(targetPattern.fx)[stepIndex];
    parts.forEach(function (symbol, halfIndex) {
      var unit = stepIndex * 2 + (parts.length === 2 ? halfIndex : 0);
      var units = parts.length === 2 ? 1 : 2;
      var source = null;
      var slot = symbol;
      var isHold = symbol === '>';
      if (symbol === '>') {
        if (held) {
          source = { start: held.start, end: Math.max(held.naturalEnd, held.cursor + halfRatio * units) };
          held.cursor += halfRatio * units;
          slot = held.slot;
        }
      } else if (symbol === '-') {
        held = null;
        if (state.silenceMode === 'texture' && state.texture) {
          source = { start: state.texture.start / sampleCount, end: state.texture.end / sampleCount };
          held = { start: source.start, cursor: source.start + halfRatio * units, naturalEnd: source.end, slot: '' };
          slot = '';
        }
      } else {
        var selected = targetFixed[symbol] || fallback(symbol).item;
        if (selected) {
          source = { start: selected.slice.start / sampleCount, end: selected.slice.end / sampleCount };
          source.end = Math.max(source.end, source.start + halfRatio * continuationUnits(stepIndex, halfIndex));
          held = { start: source.start, cursor: source.start + halfRatio * units, naturalEnd: source.end, slot: symbol };
        }
      }
      var sGain = state.stepMod && Array.isArray(state.stepMod.gain) ? clamp01(state.stepMod.gain[stepIndex]) : 0.7;
      var sPitch = state.stepMod && Array.isArray(state.stepMod.pitch) ? Math.max(-12, Math.min(12, Math.round(state.stepMod.pitch[stepIndex] || 0))) : 0;
      var sPan = state.stepMod && Array.isArray(state.stepMod.pan) ? Math.max(-1, Math.min(1, Number(state.stepMod.pan[stepIndex]) || 0)) : 0;
      events.push({
        unit: unit, step: stepIndex, half: halfIndex, slot: slot,
        start: source ? Math.max(0, Math.min(.99999, source.start)) : 0,
        end: source ? Math.max(.00001, Math.min(1, source.end)) : 0,
        rack: rackShape, hold: isHold,
        gain: sGain, pitch: sPitch, pan: sPan
      });
      if (parts.length === 1) {
        events.push({
          unit: unit + 1, step: stepIndex, half: 1, slot: slot,
          start: source ? Math.max(0, Math.min(.99999, source.start)) : 0,
          end: source ? Math.max(.00001, Math.min(1, source.end)) : 0,
          rack: rackShape, hold: source ? true : false,
          gain: sGain, pitch: sPitch, pan: sPan
        });
      }
    });
  });
  return events;
}

function projectStatePayload() {
  var sliceMemoryEvents = [0, 1, 2, 3].map(function (idx) {
    var entry = state.sliceHistory[idx];
    if (!entry || !entry.fixed) return [];
    return nativeSequencerEvents(entry.fixed, entry.pattern || activePattern());
  });

  return {
    version: 1,
    nodeId: state.nodeId || '',
    bpm: currentBpm(),
    events: nativeSequencerEvents(),
    sliceMemoryEvents: sliceMemoryEvents,
    currentPattern: state.pattern,
    customSourceSlot: state.customSourceSlot,
    workingPatternIsCustom: !!state.customPattern,
    workingPattern: clonePattern(activePattern()),
    patterns: PATTERNS.slice(0, PATTERN_LIMIT).map(function (pattern) { return pattern ? clonePattern(pattern) : null; }),
    fxRacks: state.fxRacks,
    stepMod: state.stepMod,
    fixed: fixedSetToIndices(state.fixed),
    sliceMemory: state.sliceHistory.map(function (entry) {
      return entry ? { id: entry.id, fixed: fixedSetToIndices(entry.fixed), pattern: clonePattern(entry.pattern) } : null;
    }),
    historySequence: state.historySequence,
    silenceMode: state.silenceMode,
    transientModel: state.transientModel
  };
}

function syncNativeSequencer() {
  clearTimeout(state.nativeSyncTimer);
  state.nativeSyncTimer = setTimeout(function () {
    if (!state.data) return;
    emit('setSequencerState', { json: JSON.stringify(projectStatePayload()) });
  }, 0);
}

function restoreProjectState(payload) {
  if (!payload || !state.slices.length) {
    state.pendingProjectRestore = payload;
    // Slice with the saved model, or the restored slice picks land on other slices.
    if (payload && payload.transientModel) {
      state.transientModel = payload.transientModel === 'II' ? 'II' : 'I';
      $('transientModel').value = state.transientModel;
    }
    return;
  }
  if (Array.isArray(payload.patterns)) {
    payload.patterns.slice(0, PATTERN_LIMIT).forEach(function (pattern, index) {
      if (pattern && Array.isArray(pattern.steps) && pattern.steps.length === 16)
        PATTERNS[index] = { name: 'PATTERN ' + (index + 1), steps: pattern.steps.map(normaliseStep), fx: normaliseFxSteps(pattern.fx) };
    });
  }
  state.pattern = Math.max(0, Math.min(PATTERN_LIMIT - 1, Number(payload.currentPattern) || 0));
  state.customPattern = payload.workingPatternIsCustom && payload.workingPattern
    ? { name: 'PATTERN X', steps: payload.workingPattern.steps.map(normaliseStep), fx: normaliseFxSteps(payload.workingPattern.fx) }
    : null;
  state.customSourceSlot = Math.max(1, Math.min(PATTERN_LIMIT, Number(payload.customSourceSlot) || state.pattern + 1));
  if (payload.fxRacks) ['circle','triangle','square'].forEach(function (rack) { if (payload.fxRacks[rack]) state.fxRacks[rack] = normaliseFxRack(payload.fxRacks[rack]); });
  if (payload.stepMod) {
    if (Array.isArray(payload.stepMod.gain) && payload.stepMod.gain.length === 16) state.stepMod.gain = payload.stepMod.gain.map(clamp01);
    if (Array.isArray(payload.stepMod.pitch) && payload.stepMod.pitch.length === 16) state.stepMod.pitch = payload.stepMod.pitch.map(function (v) { return Math.max(-12, Math.min(12, Math.round(Number(v) || 0))); });
    if (Array.isArray(payload.stepMod.pan) && payload.stepMod.pan.length === 16) state.stepMod.pan = payload.stepMod.pan.map(function (v) { return Math.max(-1, Math.min(1, Number(v) || 0)); });
  }
  state.fixed = fixedSetFromIndices(payload.fixed);
  state.slicePinned = { A: false, B: false, C: false };
  state.sliceHistory = Array.from({ length: 4 }, function (_, index) {
    var entry = payload.sliceMemory && payload.sliceMemory[index];
    return entry ? { id: entry.id, fixed: fixedSetFromIndices(entry.fixed), pattern: clonePattern(entry.pattern) } : null;
  });
  state.historySequence = Number(payload.historySequence) || 0;
  state.pendingProjectRestore = null;
  if (payload.silenceMode) applySilenceMode(payload.silenceMode, false);
  if (payload.transientModel) {
    state.transientModel = payload.transientModel === 'II' ? 'II' : 'I';
    $('transientModel').value = state.transientModel;
  }
  renderSequencer(); renderCircular(); renderHistoryPanel(); renderMemorySaveButton(); renderFxPanel();
  syncAllFxParameters(); syncNativeSequencer();
}

function activateSliceSet(entry, sourceLabel) {
  if (!entry || !entry.fixed) return;
  var picks = cloneFixedSet(entry.fixed);
  var memoryPattern = entry.pattern ? clonePattern(entry.pattern) : null;
  if (memoryPattern) memoryPattern.name = 'PATTERN X';
  state.activeHistoryId = entry.id;
  var isPlaying = state.playing || state.hostPlaying;
  if (isPlaying) {
    state.pendingFixed = picks;
    state.pendingMemoryPattern = memoryPattern;
    setStatus((sourceLabel || 'Slice memory') + ' queued for next loop.');
  } else {
    state.pendingFixed = null;
    state.pendingMemoryPattern = null;
    state.fixed = picks;
    if (memoryPattern) {
      state.customPattern = memoryPattern;
      state.customSourceSlot = state.pattern + 1;
      state.pendingPattern = null;
      $('patternSavePanel').hidden = true;
      renderSequencer();
    }
    renderCircular();
    setStatus((sourceLabel || 'Slice memory') + ' recalled.');
  }
  renderHistoryPanel();
  syncNativeSequencer();
}

function renderHistoryPanel() {
  var list = $('historyList');
  if (!list) return;
  var midiNotes = ['C#0', 'D0', 'D#0', 'E0'];
  var saved = state.sliceHistory.map(function (entry, index) { return { entry: entry, index: index }; })
    .filter(function (item) { return !!item.entry; });
  if (!saved.length) {
    list.innerHTML = '<span class="history-empty">NO SAVED SETS</span>';
    return;
  }
  list.innerHTML = saved.map(function (item) {
    var entry = item.entry;
    var index = item.index;
    var active = !!entry && entry.id === state.activeHistoryId;
    var classes = 'history-slot' + (active ? ' active' : '');
    return '<div class="' + classes + '" data-history-slot="' + index + '">'
      + '<button class="history-recall" aria-label="Recall slice memory ' + (index + 1) + '">'
      + '<span class="history-number">0' + (index + 1) + '<small>' + midiNotes[index] + '</small></span></button>'
      + '<button class="history-delete" aria-label="Delete slice memory ' + (index + 1) + '" title="Delete">×</button>'
      + '</div>';
  }).join('');
}

function nextEmptyMemorySlot() {
  return state.sliceHistory.findIndex(function (entry) { return !entry; });
}

function renderMemorySaveButton() {
  var button = $('saveSliceSet');
  if (!button) return;
  var slot = nextEmptyMemorySlot();
  var full = slot < 0;
  button.hidden = full;
  button.setAttribute('aria-label', full ? 'Slice memory is full' : 'Save current slice set to memory ' + (slot + 1));
}

function saveCurrentSliceSet() {
  if (!state.data) return;
  var slot = nextEmptyMemorySlot();
  if (slot < 0) return;
  var source = state.pendingFixed || state.fixed;
  var patternSource = state.pendingMemoryPattern || activePattern();
  var entry = { id: ++state.historySequence, fixed: cloneFixedSet(source), pattern: clonePattern(patternSource) };
  state.sliceHistory[slot] = entry;
  state.activeHistoryId = entry.id;
  renderMemorySaveButton();
  renderHistoryPanel();
  setStatus('Slice set saved to memory 0' + (slot + 1) + '.');
  syncNativeSequencer();
}

function deleteHistorySlot(index) {
  var entry = state.sliceHistory[index];
  if (!entry) return;
  if (entry.id === state.activeHistoryId) state.activeHistoryId = null;
  state.sliceHistory[index] = null;
  renderMemorySaveButton();
  renderHistoryPanel();
  setStatus('Slice memory 0' + (index + 1) + ' deleted.');
  syncNativeSequencer();
}

function recallHistorySlot(index, sourceLabel) {
  index = Math.max(0, Math.min(3, +index || 0));
  var entry = state.sliceHistory[index];
  if (!entry) {
    setStatus('Slice memory 0' + (index + 1) + ' is empty.');
    return;
  }
  activateSliceSet(entry, sourceLabel || ('Slice memory 0' + (index + 1)));
}

function setStatus(text) {
  var status = $('sequencerDebug');
  if (status) status.textContent = text;
}
function isSymbol(value) { return value === 'A' || value === 'B' || value === 'C' || value === '-' || value === '>'; }
function cycleSymbol(value) { return value === 'A' ? 'B' : value === 'B' ? 'C' : value === 'C' ? '-' : value === '-' ? '>' : 'A'; }
function cloneStep(step) { return Array.isArray(step) ? [step[0], step[1]] : step; }
function normaliseFxSteps(values) {
  var source = Array.isArray(values) ? values : [];
  return Array.from({ length: 16 }, function (_, index) {
    return FX_RACK_ORDER.indexOf(source[index]) > 0 ? source[index] : null;
  });
}
function clonePattern(pattern) { return { name: pattern.name, steps: pattern.steps.map(cloneStep), fx: normaliseFxSteps(pattern.fx) }; }
function activePattern() { return state.customPattern || PATTERNS[state.pattern]; }
function stepParts(step) { return Array.isArray(step) ? step : [step]; }

function normaliseStep(step) {
  if (Array.isArray(step)) {
    var first = isSymbol(step[0]) ? step[0] : '-';
    var second = isSymbol(step[1]) ? step[1] : '-';
    return [first, second];
  }
  return isSymbol(step) ? step : '-';
}

var modBarPhysics = {
  rafId: null,
  lastTime: 0,
  lastMode: 'steps',
  bars: Array.from({ length: 16 }, function () {
    return { curTop: 31, curH: 0, velTop: 0, velH: 0, targetTop: 31, targetH: 0, dragging: false };
  })
};

function applyModBarFillDom(index, topPx, hPx) {
  var el = $('stepGrid').querySelector('.mod-bar[data-step="' + index + '"] .mod-bar-fill');
  if (!el) return;
  el.style.transform = 'translate3d(0,' + topPx.toFixed(2) + 'px,0)';
  el.style.height = Math.max(0, hPx).toFixed(2) + 'px';
}

function tickModBarPhysics(now) {
  modBarPhysics.rafId = null;
  if (state.stepMode === 'steps') return;
  var dt = modBarPhysics.lastTime ? Math.min(0.032, Math.max(0.004, (now - modBarPhysics.lastTime) / 1000)) : 0.016;
  modBarPhysics.lastTime = now;
  var anyMoving = false;
  for (var i = 0; i < 16; i++) {
    var b = modBarPhysics.bars[i];
    var k = b.dragging ? 580 : 340;
    var d = b.dragging ? 44 : 31;
    var aTop = (b.targetTop - b.curTop) * k - b.velTop * d;
    var aH = (b.targetH - b.curH) * k - b.velH * d;
    b.velTop += aTop * dt;
    b.velH += aH * dt;
    b.curTop += b.velTop * dt;
    b.curH += b.velH * dt;
    var settled = Math.abs(b.targetTop - b.curTop) < 0.04 && Math.abs(b.velTop) < 0.08
               && Math.abs(b.targetH - b.curH) < 0.04 && Math.abs(b.velH) < 0.08;
    if (settled) {
      b.curTop = b.targetTop;
      b.curH = b.targetH;
      b.velTop = 0;
      b.velH = 0;
    } else {
      anyMoving = true;
    }
    applyModBarFillDom(i, b.curTop, b.curH);
  }
  if (anyMoving) {
    modBarPhysics.rafId = requestAnimationFrame(tickModBarPhysics);
  } else {
    modBarPhysics.lastTime = 0;
  }
}

function wakeModBarPhysics() {
  if (!modBarPhysics.rafId) {
    modBarPhysics.lastTime = performance.now();
    modBarPhysics.rafId = requestAnimationFrame(tickModBarPhysics);
  }
}

function computeModBarVisual(mode, index) {
  // Full flush 40px height (0..40px, center: 20px) — zero internal padding gap.
  // Numeric readout lives cleanly in the 19px lower row (#fxStepGrid).
  var trackH = 40;
  var midY = 20;
  var topPx = midY;
  var heightPx = 0;
  var label = '';
  var edited = false;
  var bipolar = mode !== 'gain';

  if (mode === 'gain') {
    var g = clamp01(state.stepMod.gain[index]);
    var gPct = Math.round(g * 100);
    edited = Math.abs(g - 0.7) > 0.015;
    heightPx = g * trackH;
    topPx = trackH - heightPx;
    label = String(gPct);
  } else if (mode === 'pitch') {
    var p = Math.max(-12, Math.min(12, Math.round(state.stepMod.pitch[index] || 0)));
    edited = p !== 0;
    heightPx = (Math.abs(p) / 12) * (trackH * 0.5);
    if (edited && heightPx < 2.5) heightPx = 2.5;
    topPx = p >= 0 ? (midY - heightPx) : midY;
    label = p > 0 ? '+' + p : String(p);
  } else {
    var pan = Math.max(-1, Math.min(1, Number(state.stepMod.pan[index]) || 0));
    edited = Math.abs(pan) >= 0.02;
    heightPx = Math.abs(pan) * (trackH * 0.5);
    if (edited && heightPx < 2.5) heightPx = 2.5;
    topPx = pan >= 0 ? (midY - heightPx) : midY;
    label = !edited ? 'C' : (pan > 0 ? 'R' + Math.round(pan * 100) : 'L' + Math.round(-pan * 100));
  }
  return { topPx: topPx, heightPx: heightPx, label: label, edited: edited, bipolar: bipolar };
}

function renderModBarHtml(mode, index, silent, animateFromRest) {
  var v = computeModBarVisual(mode, index);
  var b = modBarPhysics.bars[index];
  b.targetTop = v.topPx;
  b.targetH = v.heightPx;
  if (animateFromRest) {
    b.curTop = mode === 'gain' ? 40 : 20;
    b.curH = 0;
    b.velTop = 0;
    b.velH = 0;
  } else {
    b.curTop = v.topPx;
    b.curH = v.heightPx;
  }
  var anchor = v.bipolar ? '<span class="mod-bar-anchor"></span>' : '';
  return '<div class="mod-bar' + (silent ? ' silent-mod' : '') + (v.edited ? ' is-edited' : '') + '" data-step="' + index + '" role="slider" aria-label="Step ' + (index + 1) + ' ' + mode + '">'
    + anchor
    + '<span class="mod-bar-fill" style="transform:translate3d(0,' + b.curTop.toFixed(2) + 'px,0);height:' + b.curH.toFixed(2) + 'px"></span>'
    + '</div>';
}

function updateStepModeButton() {
  var btn = $('stepModeToggle');
  var panel = $('analysisPanel');
  var isMod = state.stepMode !== 'steps';
  if (btn) {
    btn.textContent = state.stepMode.toUpperCase();
    btn.classList.toggle('is-mod', isMod);
  }
  if (panel) panel.classList.toggle('mod-lane-active', isMod);
}

// Updates target in place and wakes critically-damped 60/120Hz spring loop
function updateSingleModBar(index) {
  var el = $('stepGrid').querySelector('.mod-bar[data-step="' + index + '"]');
  var v = computeModBarVisual(state.stepMode, index);
  if (el) {
    el.classList.toggle('is-edited', v.edited);
  }
  var readout = $('fxStepGrid').querySelector('.fx-step.mod-readout[data-step="' + index + '"]');
  if (readout) {
    readout.textContent = v.label;
    readout.classList.toggle('is-edited', v.edited);
  }
  var b = modBarPhysics.bars[index];
  b.targetTop = v.topPx;
  b.targetH = v.heightPx;
  wakeModBarPhysics();
}

var patternSynapseWave = { raf: 0, start: 0, stepDone: [], fxDone: [] };

function cancelPatternSynapseWave() {
  if (patternSynapseWave.raf) {
    cancelAnimationFrame(patternSynapseWave.raf);
    patternSynapseWave.raf = 0;
  }
}

function pulseSynapseClass(el, className) {
  if (!el) return;
  el.classList.remove('synapse-fire', 'synapse-pass', 'synapse-fx-fire', 'synapse-fx-pass');
  void el.offsetWidth;
  el.classList.add(className);
}

function mutateStepCellInPlace(index, pattern) {
  var cell = $('stepGrid').querySelector('[data-step="' + index + '"]');
  if (!cell) return;
  var parts = stepParts(pattern.steps[index]);
  var isSilent = parts.every(function (symbol) { return symbol === '-'; });
  if (cell.classList.contains('mod-bar')) {
    cell.classList.toggle('silent-mod', isSilent);
  } else {
    var playingEl = cell.querySelector('.step-half.playing');
    var playingHalf = playingEl ? (Number(playingEl.getAttribute('data-half')) || 0) : -1;
    var activeHalf = playingHalf >= 0 ? Math.min(playingHalf, parts.length - 1) : -1;
    var halves = parts.map(function (symbol, half) {
      var className = symbol === '-' ? 'silent' : symbol === '>' ? 'hold' : symbol.toLowerCase();
      return '<span class="step-half ' + className + (half === activeHalf ? ' playing' : '') + '" data-half="' + half + '">' + symbol + '</span>';
    }).join('');
    cell.classList.toggle('double', parts.length === 2);
    cell.innerHTML = halves;
  }
  pulseSynapseClass(cell, isSilent ? 'synapse-pass' : 'synapse-fire');
}

function mutateFxCellInPlace(index, pattern, assignments) {
  var fxEl = $('fxStepGrid').querySelector('.fx-step[data-step="' + index + '"]');
  if (!fxEl) return;
  var isSilent = stepParts(pattern.steps[index]).every(function (symbol) { return symbol === '-'; });
  var isMod = state.stepMode !== 'steps';
  fxEl.classList.toggle('silent-step-fx', isSilent);
  if (isMod) {
    pulseSynapseClass(fxEl, isSilent ? 'synapse-fx-pass' : 'synapse-fx-fire');
  } else {
    var rack = assignments[index];
    fxEl.classList.remove('has-fx', 'circle', 'triangle', 'square');
    if (rack) fxEl.classList.add('has-fx', rack);
    fxEl.innerHTML = rack ? '<i class="rack-shape ' + rack + '"></i>' : '';
    pulseSynapseClass(fxEl, rack ? 'synapse-fx-fire' : 'synapse-fx-pass');
  }
}

function startPatternSynapseWave() {
  var reduced = window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  var existingSteps = $('stepGrid').querySelectorAll('[data-step]');
  var existingFx = $('fxStepGrid').querySelectorAll('.fx-step');
  if (reduced || existingSteps.length !== 16 || existingFx.length !== 16) {
    renderSequencer();
    return;
  }
  cancelPatternSynapseWave();
  var pattern = activePattern();
  var assignments = normaliseFxSteps(pattern.fx);
  var title = $('patternTitle');
  title.textContent = state.customPattern ? 'PATTERN X' : PATTERNS[state.pattern].name;
  title.classList.toggle('editable', !!state.customPattern);
  title.setAttribute('aria-disabled', state.customPattern ? 'false' : 'true');
  updateStepModeButton();
  syncNativeSequencer();

  patternSynapseWave.start = performance.now();
  patternSynapseWave.stepDone = new Array(16);
  patternSynapseWave.fxDone = new Array(16);
  var lastFxAt = 15 * 14 + 3 * 20 + 20;

  function tick(now) {
    var elapsed = now - patternSynapseWave.start;
    for (var i = 0; i < 16; i++) {
      var stepAt = i * 14 + Math.floor(i / 4) * 20;
      var fxAt = stepAt + 20;
      if (!patternSynapseWave.stepDone[i] && elapsed >= stepAt) {
        patternSynapseWave.stepDone[i] = true;
        mutateStepCellInPlace(i, pattern);
      }
      if (!patternSynapseWave.fxDone[i] && elapsed >= fxAt) {
        patternSynapseWave.fxDone[i] = true;
        mutateFxCellInPlace(i, pattern, assignments);
      }
    }
    if (elapsed < lastFxAt + 300) {
      patternSynapseWave.raf = requestAnimationFrame(tick);
    } else {
      patternSynapseWave.raf = 0;
      Array.prototype.forEach.call($('stepGrid').querySelectorAll('[data-step]'), function (el) {
        el.classList.remove('synapse-fire', 'synapse-pass');
      });
      Array.prototype.forEach.call($('fxStepGrid').querySelectorAll('.fx-step'), function (el) {
        el.classList.remove('synapse-fx-fire', 'synapse-fx-pass');
      });
    }
  }
  patternSynapseWave.raf = requestAnimationFrame(tick);
}

function renderSequencer() {
  cancelPatternSynapseWave();
  var pattern = activePattern();
  var title = $('patternTitle');
  title.textContent = state.customPattern ? 'PATTERN X' : PATTERNS[state.pattern].name;
  title.classList.toggle('editable', !!state.customPattern);
  title.setAttribute('aria-disabled', state.customPattern ? 'false' : 'true');
  updateStepModeButton();
  var groups = [];
  var isMod = state.stepMode !== 'steps';
  var animateFromRest = isMod && modBarPhysics.lastMode !== state.stepMode;
  modBarPhysics.lastMode = state.stepMode;
  for (var g = 0; g < 16; g += 4) {
    var cells = [];
    for (var i = g; i < g + 4; i++) {
      var parts = stepParts(pattern.steps[i]);
      if (isMod) {
        var isSilent = parts.every(function (symbol) { return symbol === '-'; });
        cells.push(renderModBarHtml(state.stepMode, i, isSilent, animateFromRest));
      } else {
        var halves = parts.map(function (symbol, half) {
          var className = symbol === '-' ? 'silent' : symbol === '>' ? 'hold' : symbol.toLowerCase();
          return '<span class="step-half ' + className + '" data-half="' + half + '">' + symbol + '</span>';
        }).join('');
        cells.push('<button type="button" class="step-cell' + (parts.length === 2 ? ' double' : '') + '" data-step="' + i + '" aria-label="Step ' + (i + 1) + '">' + halves + '</button>');
      }
    }
    groups.push('<div class="step-group">' + cells.join('') + '</div>');
  }
  $('stepGrid').innerHTML = groups.join('');
  if (animateFromRest) wakeModBarPhysics();
  renderFxLane();
  syncNativeSequencer();
}

function renderFxLane() {
  var pattern = activePattern();
  var assignments = normaliseFxSteps(pattern.fx);
  var isMod = state.stepMode !== 'steps';
  var groups = [];
  for (var g = 0; g < 16; g += 4) {
    var cells = [];
    for (var i = g; i < g + 4; i++) {
      var silent = stepParts(pattern.steps[i]).every(function (symbol) { return symbol === '-'; });
      if (isMod) {
        var v = computeModBarVisual(state.stepMode, i);
        cells.push('<button type="button" class="fx-step mod-readout' + (v.edited ? ' is-edited' : '') + (silent ? ' silent-step-fx' : '') + '" data-step="' + i + '" title="Reset step ' + (i + 1) + '" aria-label="Step ' + (i + 1) + ' value">' + v.label + '</button>');
      } else {
        var rack = assignments[i];
        var shape = rack ? '<i class="rack-shape ' + rack + '"></i>' : '';
        cells.push('<button type="button" class="fx-step' + (rack ? ' has-fx ' + rack : '') + (silent ? ' silent-step-fx' : '') + '" data-step="' + i + '" aria-label="Step ' + (i + 1) + ' effect rack">' + shape + '</button>');
      }
    }
    groups.push('<div class="fx-group">' + cells.join('') + '</div>');
  }
  $('fxStepGrid').innerHTML = groups.join('');
}

function highlight(stepIndex, halfIndex) {
  Array.prototype.forEach.call($('stepGrid').querySelectorAll('.step-half, .mod-bar'), function (element) {
    element.classList.remove('playing');
  });
  Array.prototype.forEach.call($('fxStepGrid').querySelectorAll('.fx-step'), function (element) {
    element.classList.remove('playing');
  });
  if (stepIndex < 0) return;
  var stepCell = $('stepGrid').querySelector('[data-step="' + stepIndex + '"]');
  if (stepCell) {
    if (stepCell.classList.contains('mod-bar')) {
      stepCell.classList.add('playing');
    } else {
      var halves = stepCell.querySelectorAll('.step-half');
      if (halves.length > 1) {
        var targetHalf = halves[halfIndex] ? halfIndex : 0;
        halves[targetHalf].classList.add('playing');
      } else if (halves.length === 1) {
        halves[0].classList.add('playing');
      }
    }
  }
  var fxTarget = $('fxStepGrid').querySelector('[data-step="' + stepIndex + '"]');
  if (fxTarget) fxTarget.classList.add('playing');

  var fxPanel = $('fxPanel');
  if (fxPanel && fxPanel.classList.contains('open')) {
    var effects = effectsForStep(stepIndex);
    var distortVis = fxPanel.querySelector('.fx-vis-distort');
    var delayVis = fxPanel.querySelector('.fx-vis-delay');
    var autopanVis = fxPanel.querySelector('.fx-vis-autopan');
    var reverseVis = fxPanel.querySelector('.fx-vis-reverse');
    var tapestopVis = fxPanel.querySelector('.fx-vis-tapestop');
    var filterVis = fxPanel.querySelector('.fx-vis-filter');

    if (distortVis) distortVis.classList.toggle('firing', !!(effects && effects.distortAmount > 0.05));
    if (delayVis) delayVis.classList.toggle('firing', !!(effects && effects.delayAmount > 0.05));
    if (autopanVis) autopanVis.classList.toggle('firing', !!(effects && effects.autoPanSpread > 0.05));
    if (reverseVis) reverseVis.classList.toggle('firing', !!(effects && effects.reverseOn));
    if (tapestopVis) tapestopVis.classList.toggle('firing', !!(effects && effects.tapeStopOn));
    if (filterVis) filterVis.classList.toggle('firing', !!(effects && effects.filterAmount > 0.05));
  }
}

function ensureCustomPattern() {
  if (!state.customPattern) {
    state.customPattern = clonePattern(PATTERNS[state.pattern]);
    state.customPattern.name = 'PATTERN X';
    state.customSourceSlot = state.pattern + 1;
  }
  state.pendingPattern = null;
  state.pendingMemoryPattern = null;
}

function editStep(stepIndex, halfIndex) {
  ensureCustomPattern();
  var step = state.customPattern.steps[stepIndex];
  if (Array.isArray(step)) step[halfIndex] = cycleSymbol(step[halfIndex]);
  else state.customPattern.steps[stepIndex] = cycleSymbol(step);
  renderSequencer();
  persistFxRacks();
  setStatus('Pattern edited. Click PATTERN X to save.');
}

function clearStep(stepIndex) {
  ensureCustomPattern();
  var step = state.customPattern.steps[stepIndex];
  if (step === '-' || (Array.isArray(step) && step[0] === '-' && step[1] === '-'))
    return;
  state.customPattern.steps[stepIndex] = '-';
  renderSequencer();
  persistFxRacks();
  setStatus('Step ' + (stepIndex + 1) + ' cleared.');
}

function resizeStep(stepIndex, makeDouble) {
  ensureCustomPattern();
  var step = state.customPattern.steps[stepIndex];
  if (makeDouble && !Array.isArray(step)) state.customPattern.steps[stepIndex] = [step, '-'];
  if (!makeDouble && Array.isArray(step)) state.customPattern.steps[stepIndex] = step[0];
  renderSequencer();
  persistFxRacks();
  setStatus(makeDouble ? 'Step ' + (stepIndex + 1) + ' split into two 1/32 notes.' : 'Step ' + (stepIndex + 1) + ' returned to 1/16.');
}

function editFxStep(stepIndex) {
  ensureCustomPattern();
  state.customPattern.fx = normaliseFxSteps(state.customPattern.fx);
  var current = state.customPattern.fx[stepIndex];
  state.customPattern.fx[stepIndex] = FX_RACK_ORDER[(FX_RACK_ORDER.indexOf(current) + 1) % FX_RACK_ORDER.length];
  renderSequencer();
  persistFxRacks();
}

function clearFxStep(stepIndex) {
  ensureCustomPattern();
  state.customPattern.fx = normaliseFxSteps(state.customPattern.fx);
  if (!state.customPattern.fx[stepIndex]) return;
  state.customPattern.fx[stepIndex] = null;
  renderSequencer();
  persistFxRacks();
  setStatus('FX Step ' + (stepIndex + 1) + ' cleared.');
}

function applyPending() {
  var changed = false;
  if (state.pendingPattern !== null) {
    state.pattern = state.pendingPattern;
    state.pendingPattern = null;
    state.customPattern = null;
    $('patternSavePanel').hidden = true;
    renderSequencer();
    changed = true;
  }
  if (state.pendingMemoryPattern) {
    state.customPattern = clonePattern(state.pendingMemoryPattern);
    state.customPattern.name = 'PATTERN X';
    state.customSourceSlot = state.pattern + 1;
    state.pendingMemoryPattern = null;
    state.pendingPattern = null;
    $('patternSavePanel').hidden = true;
    renderSequencer();
    changed = true;
  }
  if (state.pendingFixed) {
    state.fixed = state.pendingFixed;
    state.pendingFixed = null;
    var unpinned = ['A', 'B', 'C'].filter(function (g) { return !(state.slicePinned && state.slicePinned[g]); });
    triggerSliceRefreshWave(unpinned);
    setStatus('New slice selection applied.');
    changed = true;
  }
  if (changed) syncNativeSequencer();
}

function sequencerTimeline() {
  var timeline = [];
  activePattern().steps.forEach(function (step, stepIndex) {
    var parts = stepParts(step);
    parts.forEach(function (symbol, halfIndex) {
      timeline.push({ symbol: symbol, step: stepIndex, half: halfIndex, units: parts.length === 2 ? 1 : 2 });
    });
  });
  return timeline;
}

function continuationUnits(stepIndex, halfIndex) {
  var timeline = sequencerTimeline();
  var current = -1;
  for (var i = 0; i < timeline.length; i++)
    if (timeline[i].step === stepIndex && timeline[i].half === halfIndex) { current = i; break; }
  if (current < 0) return 2;
  var units = timeline[current].units;
  for (var offset = 1; offset < timeline.length; offset++) {
    var next = timeline[(current + offset) % timeline.length];
    if (next.symbol !== '>') break;
    units += next.units;
  }
  return units;
}

function continuationEnd(start, naturalEnd, stepIndex, halfIndex) {
  var sampleCount = state.data && Math.floor(state.data.peaks.length / 2);
  if (!sampleCount || !state.data.duration) return naturalEnd;
  var bpm = currentBpm();
  var halfStepSeconds = (60000 / bpm / 4) / 2000;
  var overviewSamplesPerSecond = sampleCount / state.data.duration;
  var heldEnd = start + continuationUnits(stepIndex, halfIndex) * halfStepSeconds * overviewSamplesPerSecond;
  return Math.min(sampleCount, Math.max(naturalEnd, heldEnd));
}

function timelineUnitSamples() {
  var sampleCount = state.data && Math.floor(state.data.peaks.length / 2);
  if (!sampleCount || !state.data.duration) return 0;
  return (60000 / currentBpm() / 8) / 1000 * sampleCount / state.data.duration;
}

function rememberHeldSource(start, naturalEnd, slot, stepIndex, halfIndex) {
  var parts = stepParts(activePattern().steps[stepIndex]);
  state.heldSource = {
    cursor: start + (parts.length === 2 ? 1 : 2) * timelineUnitSamples(),
    naturalEnd: naturalEnd,
    slot: slot || null
  };
}

function continueHeldSource(stepIndex, halfIndex) {
  if (!state.heldSource || !state.data) return;
  var sampleCount = Math.floor(state.data.peaks.length / 2);
  var start = Math.max(0, Math.min(sampleCount - 1, state.heldSource.cursor));
  var end = continuationEnd(start, Math.max(start + 1, state.heldSource.naturalEnd), stepIndex, halfIndex);
  if (end > start)
    previewRange(start, end, state.heldSource.slot, effectsForStep(stepIndex));
  var parts = stepParts(activePattern().steps[stepIndex]);
  state.heldSource.cursor = start + (parts.length === 2 ? 1 : 2) * timelineUnitSamples();
}

function triggerSymbol(symbol, stepIndex, halfIndex) {
  if (symbol === '>') {
    continueHeldSource(stepIndex, halfIndex);
    return;
  }
  var effects = effectsForStep(stepIndex);
  if (symbol === '-') {
    if (state.silenceMode === 'texture' && state.texture) {
      previewRange(state.texture.start, continuationEnd(state.texture.start, state.texture.end, stepIndex, halfIndex), null, effects);
      rememberHeldSource(state.texture.start, state.texture.end, null, stepIndex, halfIndex);
    }
    return;
  }
  var result = { item: state.fixed[symbol], note: '' };
  if (result.item) {
    preview(result.item.index, symbol, continuationEnd(result.item.slice.start, result.item.slice.end, stepIndex, halfIndex), effects);
    rememberHeldSource(result.item.slice.start, result.item.slice.end, symbol, stepIndex, halfIndex);
  } else {
    result = fallback(symbol);
    if (result.item) {
      preview(result.item.index, symbol, continuationEnd(result.item.slice.start, result.item.slice.end, stepIndex, halfIndex), effects);
      rememberHeldSource(result.item.slice.start, result.item.slice.end, symbol, stepIndex, halfIndex);
    }
    setStatus(result.note);
  }
}

function enforceTapeStopBoundary(stepIndex, symbol) {
  var effects = effectsForStep(stepIndex);
  var tapeStopNow = !!(effects && effects.tapeStopOn);
  if (state.activeTapeStop && !tapeStopNow && symbol !== '>') {
    emit('stopDrySlicePreview', {});
    state.playback = null;
  }
  state.activeTapeStop = tapeStopNow;
}

function tick(nextDelay) {
  if (!state.playing) return;
  if (state.seqStep === 0) applyPending();
  var currentStep = state.seqStep;
  var symbols = stepParts(activePattern().steps[currentStep]);
  var interval = 60000 / currentBpm() / 4;
  enforceTapeStopBoundary(currentStep, symbols[0]);
  highlight(currentStep, 0);
  triggerSymbol(symbols[0], currentStep, 0);
  clearTimeout(state.subTimer);
  if (symbols.length === 2) {
    state.subTimer = setTimeout(function () {
      if (!state.playing) return;
      highlight(currentStep, 1);
      triggerSymbol(symbols[1], currentStep, 1);
    }, interval / 2);
  }
  state.seqStep = (state.seqStep + 1) % 16;
  state.seqTimer = setTimeout(tick, Number.isFinite(nextDelay) ? Math.max(1, nextDelay) : interval);
}

function setTransportIcon(playing) {
  var button = $('transportToggle');
  button.classList.toggle('is-playing', playing);
  button.setAttribute('aria-label', playing ? 'Pause' : 'Play');
  button.title = playing ? 'Pause' : 'Play';
}

function start() {
  if (state.playing || !state.slices.length) {
    setStatus(state.slices.length ? 'Already playing.' : 'Load a sample first.');
    return;
  }
  state.playing = true;
  state.midiOwnsTransport = false;
  if (!state.paused) state.seqStep = 0;
  state.paused = false;
  setTransportIcon(true);
  syncNativeSequencer();
  emit('setSequencerPlaying', { playing: true, bpm: currentBpm() });
}

function pause(reset) {
  state.playing = false;
  state.paused = !reset;
  clearTimeout(state.seqTimer);
  clearTimeout(state.subTimer);
  cancelAnimationFrame(state.animation);
  state.playback = null;
  state.midiOwnsTransport = false;
  highlight(-1);
  if (reset) {
    state.seqStep = 0;
    state.heldSource = null;
    state.activeTapeStop = false;
  }
  setTransportIcon(false);
  emit('setSequencerPlaying', { playing: false, bpm: currentBpm() });
  renderCircular();
  setStatus(reset ? 'Stopped.' : 'Paused.');
}

function toggleTransport() { if (state.playing) pause(false); else start(); }

function stopMidiPattern() {
  clearTimeout(state.midiStartTimer);
  state.midiStartTimer = null;
  if (state.midiOwnsTransport) pause(true);
  state.midiOwnsTransport = false;
}

function startMidiPattern(payload) {
  clearTimeout(state.midiStartTimer);
  state.midiStartTimer = null;
  if (!state.slices.length) return;

  if (state.playing && !state.midiOwnsTransport) pause(true);
  state.midiOwnsTransport = true;
  state.seqStep = 0;
  state.paused = false;
  state.playing = true;
  setTransportIcon(true);
  syncNativeSequencer();
}

function weightedSymbol(options) {
  var total = options.reduce(function (sum, option) { return sum + option[1]; }, 0);
  var roll = Math.random() * total;
  for (var i = 0; i < options.length; i++) {
    roll -= options[i][1];
    if (roll <= 0) return options[i][0];
  }
  return options[options.length - 1][0];
}

function composedSymbol(position, fill) {
  var strong = position % 4 === 0;
  var intermediate = position % 2 === 0 && !strong;
  if (fill) {
    if (strong) return weightedSymbol([['A',28],['B',28],['C',12],['-',22],['>',10]]);
    if (intermediate) return weightedSymbol([['A',7],['B',35],['C',28],['-',20],['>',10]]);
    return weightedSymbol([['A',2],['B',23],['C',40],['-',23],['>',12]]);
  }
  if (position === 0) return weightedSymbol([['A',64],['B',10],['C',3],['-',22],['>',1]]);
  if (strong) return weightedSymbol([['A',48],['B',17],['C',5],['-',28],['>',2]]);
  if (intermediate) return weightedSymbol([['A',9],['B',42],['C',16],['-',30],['>',3]]);
  return weightedSymbol([['A',2],['B',13],['C',33],['-',47],['>',5]]);
}

function countSymbol(steps, symbol) {
  return steps.reduce(function (count, value) { return count + (stepParts(value).indexOf(symbol) >= 0 ? 1 : 0); }, 0);
}

function primarySymbol(value) { return stepParts(value)[0] || '-'; }

function createRandomDoubleSteps(steps) {
  if (Math.random() > .68) return steps;
  var targets = steps.map(function (value, index) { return { value: value, index: index }; })
    .filter(function (item) { return ['A', 'B', 'C'].indexOf(primarySymbol(item.value)) >= 0; });
  var count = Math.min(targets.length, Math.random() < .72 ? 1 : 2);
  while (count-- > 0 && targets.length) {
    var target = targets.splice(Math.floor(Math.random() * targets.length), 1)[0];
    var first = primarySymbol(target.value);
    var second = composedSymbol(target.index, true);
    if (second === first || second === '>') second = first === 'A' ? 'B' : 'C';
    steps[target.index] = [first, second];
  }
  return steps;
}

function createRandomFxSteps(steps) {
  return steps.map(function (value) {
    var active = stepParts(value).some(function (symbol) { return symbol === 'A' || symbol === 'B' || symbol === 'C'; });
    if (!active || Math.random() > .32) return null;
    var choices = ['circle', 'triangle', 'square'];
    return choices[Math.floor(Math.random() * choices.length)];
  });
}

function repairGroove(steps, minA, maxA, minSilence) {
  var result = steps.slice();
  var aCount = countSymbol(result, 'A');
  var strongSlots = result.map(function (_, index) { return index; }).filter(function (index) { return index % 4 === 0; });

  while (aCount < minA) {
    var openStrong = strongSlots.filter(function (index) { return result[index] !== 'A'; });
    var target = openStrong.length ? openStrong[Math.floor(Math.random() * openStrong.length)] : Math.floor(Math.random() * result.length);
    result[target] = 'A';
    aCount++;
  }

  if (aCount > maxA) {
    var excess = result.map(function (symbol, index) { return { symbol: symbol, index: index }; })
      .filter(function (item) { return item.symbol === 'A'; })
      .sort(function (left, right) { return (left.index % 4 === 0) - (right.index % 4 === 0); });
    while (aCount > maxA && excess.length) {
      var removed = excess.shift().index;
      result[removed] = removed % 2 === 0 ? 'B' : '-';
      aCount--;
    }
  }

  var silence = countSymbol(result, '-');
  if (silence < minSilence) {
    var quietable = result.map(function (symbol, index) { return { symbol: symbol, index: index }; })
      .filter(function (item) { return item.symbol !== 'A' && item.symbol !== '-' && item.symbol !== '>'; })
      .sort(function (left, right) { return (right.index % 2) - (left.index % 2); });
    while (silence < minSilence && quietable.length) {
      result[quietable.shift().index] = '-';
      silence++;
    }
  }

  for (var i = 2; i < result.length; i++) {
    if (result[i] === result[i - 1] && result[i] === result[i - 2] && result[i] !== '-')
      result[i] = i % 2 ? '-' : 'C';
  }

  var gap = 0;
  for (var step = 0; step < result.length; step++) {
    if (result[step] === 'A' || result[step] === 'B' || result[step] === 'C') gap = 0;
    else gap++;
    if (gap >= 5) {
      result[step] = step % 2 === 0 ? 'B' : 'C';
      gap = 0;
    }
  }
  return result;
}

function createComposedCandidate(repeatHalf) {
  var fill = Math.random() < (repeatHalf ? 0.34 : 0.25);
  var steps = [];
  var i;

  if (repeatHalf) {
    for (i = 0; i < 8; i++) steps.push(composedSymbol(i, false));
    steps = repairGroove(steps, 1, 2, 2);
    steps = steps.concat(steps.slice());
    if (fill) {
      var changes = Math.random() < 0.72 ? 1 : 2;
      for (i = 16 - changes; i < 16; i++) {
        var replacement = composedSymbol(i, true);
        steps[i] = replacement === steps[i] ? (i % 2 ? 'C' : 'B') : replacement;
      }
    }
  } else {
    for (i = 0; i < 16; i++) steps.push(composedSymbol(i, fill && i >= 12));
    steps = repairGroove(steps, 1, 4, 4);
  }

  return { steps: steps, repeatHalf: repeatHalf, fill: fill };
}

function scoreGroove(candidate) {
  var steps = candidate.steps;
  var score = 0;
  var aCount = countSymbol(steps, 'A');
  var silence = countSymbol(steps, '-');
  var audibleFirstTwelve = 0;
  var longestGap = 0;
  var currentGap = 0;

  score += aCount >= 1 && aCount <= 4 ? 18 - Math.abs(2.5 - aCount) * 3 : -30;
  score += silence >= 5 && silence <= 9 ? 16 - Math.abs(7 - silence) * 2 : -Math.abs(7 - silence) * 5;

  for (var i = 0; i < 16; i++) {
    var symbol = primarySymbol(steps[i]);
    var strong = i % 4 === 0;
    var intermediate = i % 2 === 0 && !strong;
    if (symbol === 'A') score += strong ? 6 : -5;
    if (symbol === 'B') score += intermediate ? 4 : strong ? 1 : 0;
    if (symbol === 'C') score += i % 2 ? 3 : strong ? -4 : 1;
    if (symbol === '-') score += 0.7;
    if (symbol === '>') score += i > 0 && primarySymbol(steps[i - 1]) !== '-' ? 1.5 : -3;
    if (i < 12 && (symbol === 'A' || symbol === 'B' || symbol === 'C')) audibleFirstTwelve++;

    if (symbol === '-' || symbol === '>') {
      currentGap++;
      longestGap = Math.max(longestGap, currentGap);
    } else currentGap = 0;

    if (i >= 2 && symbol === primarySymbol(steps[i - 1]) && symbol === primarySymbol(steps[i - 2]) && symbol !== '-') score -= 14;
    if (i >= 3 && symbol === primarySymbol(steps[i - 1]) && symbol === primarySymbol(steps[i - 2]) && symbol === primarySymbol(steps[i - 3])) score -= 18;
  }

  score += audibleFirstTwelve >= 4 && audibleFirstTwelve <= 8 ? 12 : -Math.abs(6 - audibleFirstTwelve) * 3;
  score -= Math.max(0, longestGap - 4) * 7;

  var differences = 0;
  for (var half = 0; half < 8; half++) if (primarySymbol(steps[half]) !== primarySymbol(steps[half + 8])) differences++;
  if (candidate.repeatHalf) {
    score += differences === 0 ? 15 : differences <= 2 ? 20 : -differences * 3;
    for (var early = 0; early < 6; early++) if (primarySymbol(steps[early]) !== primarySymbol(steps[early + 8])) score -= 8;
    if (candidate.fill && differences >= 1 && differences <= 2) score += 7;
  } else {
    score += differences >= 3 && differences <= 7 ? 9 : 0;
  }

  var finalDensity = steps.slice(12).filter(function (symbol) { return primarySymbol(symbol) !== '-'; }).length;
  if (candidate.fill) score += finalDensity >= 2 && finalDensity <= 4 ? 6 : -4;
  else if (finalDensity === 4) score -= 3;
  var fxCount = candidate.fx ? candidate.fx.filter(Boolean).length : 0;
  score += fxCount >= 1 && fxCount <= 6 ? 4 : fxCount > 6 ? -4 : 0;
  return score;
}

function createRandomPattern() {
  var repeatHalf = Math.random() < 0.75;
  var candidates = [];
  for (var i = 0; i < 20; i++) {
    var candidate = createComposedCandidate(repeatHalf);
    candidate.steps = createRandomDoubleSteps(candidate.steps);
    candidate.fx = createRandomFxSteps(candidate.steps);
    candidate.score = scoreGroove(candidate);
    candidates.push(candidate);
  }
  candidates.sort(function (left, right) { return right.score - left.score; });
  var selected = candidates[Math.floor(Math.random() * Math.min(3, candidates.length))];
  return { name: 'PATTERN X', steps: selected.steps.map(cloneStep), fx: normaliseFxSteps(selected.fx) };
}

function randomPattern() {
  state.customPattern = createRandomPattern();
  state.customSourceSlot = state.pattern + 1;
  state.pendingPattern = null;
  state.pendingMemoryPattern = null;
  $('patternSavePanel').hidden = true;
  startPatternSynapseWave();
  persistFxRacks();
  setStatus('Random Pattern X created.');
}

function availablePatternIndices() {
  var available = [];
  for (var index = 0; index < Math.min(PATTERN_LIMIT, PATTERNS.length); index++)
    if (PATTERNS[index] && Array.isArray(PATTERNS[index].steps)) available.push(index);
  return available;
}

function browsePattern(direction) {
  var available = availablePatternIndices();
  if (!available.length) return;
  var reference = state.customPattern ? state.customSourceSlot - 1 : state.pattern;
  var position = available.indexOf(reference);
  if (position < 0) position = 0;
  position = (position + direction + available.length) % available.length;
  state.pattern = available[position];
  state.customPattern = null;
  state.pendingPattern = null;
  state.pendingMemoryPattern = null;
  $('patternSavePanel').hidden = true;
  renderSequencer();
  persistFxRacks();
}

function randomSlices() {
  if (!state.slices || !state.slices.length) return;
  var sampleCount = Math.floor(waveformPeaks(state.data).length / 2);
  var rate = sampleCount / Math.max(0.001, (state.data && state.data.duration) || 1);
  var current = state.pendingFixed || state.fixed;
  state.sliceUndo.push(cloneFixedSet(current));
  if (state.sliceUndo.length > 16) state.sliceUndo.shift();

  var slices = state.slices;
  var count = slices.length;
  var usedIndices = [];
  var chosenSlices = [];

  function pickRandomFor(grade, pool) {
    if (state.slicePinned && state.slicePinned[grade] && current[grade]) {
      usedIndices.push(current[grade].index);
      chosenSlices.push(current[grade].slice);
      return current[grade];
    }

    // Filter available by unused index AND non-overlapping with already chosen slices
    var available = pool.filter(function (idx) {
      if (usedIndices.indexOf(idx) >= 0) return false;
      var s = slices[idx];
      for (var c = 0; c < chosenSlices.length; c++) {
        if (doSlicesOverlap(s, chosenSlices[c], 0)) return false;
      }
      return true;
    });

    // If pool is exhausted due to overlap constraint, try from entire slice list non-overlapping
    if (!available.length) {
      available = [];
      for (var i = 0; i < count; i++) {
        if (usedIndices.indexOf(i) < 0) {
          var s = slices[i];
          var overlaps = false;
          for (var c = 0; c < chosenSlices.length; c++) {
            if (doSlicesOverlap(s, chosenSlices[c], 0)) { overlaps = true; break; }
          }
          if (!overlaps) available.push(i);
        }
      }
    }

    // Ultimate fallback if entire file is 1 single slice
    if (!available.length) {
      available = [];
      for (var i = 0; i < count; i++) {
        if (usedIndices.indexOf(i) < 0) available.push(i);
      }
    }
    if (!available.length) available = [0];

    var currentIdx = current[grade] ? current[grade].index : -1;
    var candidates = available.filter(function (idx) { return idx !== currentIdx; });
    var chosenIdx = (candidates.length ? candidates : available)[Math.floor(Math.random() * (candidates.length ? candidates.length : available.length))];
    usedIndices.push(chosenIdx);

    var slice = Object.assign({}, slices[chosenIdx]);
    slice.grade = grade;
    var minSec = grade === 'A' ? 0.08 : grade === 'B' ? 0.08 : 0.05;
    var minSamples = Math.max(8, Math.round(rate * minSec));
    if (slice.end - slice.start < minSamples) {
      var wantedEnd = slice.start + minSamples;
      for (var c = 0; c < chosenSlices.length; c++) {
        if (chosenSlices[c].start > slice.start && wantedEnd > chosenSlices[c].start) {
          wantedEnd = chosenSlices[c].start;
        }
      }
      slice.end = Math.min(sampleCount, Math.max(slice.start + 4, wantedEnd));
    }
    chosenSlices.push(slice);
    return { index: chosenIdx, slice: slice };
  }

  var poolSize = Math.max(2, Math.ceil(count * 0.5));

  var rankA = slices.map(function (s, i) {
    return { index: i, score: (s.classScores && s.classScores.A) || 0 };
  }).sort(function (a, b) { return b.score - a.score; }).map(function (item) { return item.index; });
  var poolA = rankA.slice(0, poolSize);

  var rankB = slices.map(function (s, i) {
    return { index: i, score: (s.classScores && s.classScores.B) || 0 };
  }).sort(function (a, b) { return b.score - a.score; }).map(function (item) { return item.index; });
  var poolB = rankB.slice(0, poolSize);

  var rankC = slices.map(function (s, i) {
    return { index: i, score: (s.classScores && s.classScores.C) || 0 };
  }).sort(function (a, b) { return b.score - a.score; }).map(function (item) { return item.index; });
  var poolC = rankC.slice(0, poolSize);

  var picks = {
    A: pickRandomFor('A', poolA),
    B: pickRandomFor('B', poolB),
    C: pickRandomFor('C', poolC)
  };

  state.activeHistoryId = null;
  renderHistoryPanel();
  var changedGrades = ['A', 'B', 'C'].filter(function (g) { return !(state.slicePinned && state.slicePinned[g]); });
  if (state.playing) {
    state.pendingFixed = picks;
    triggerSliceRefreshWave(changedGrades);
    setStatus('New random slices queued for next loop (Ctrl+Z to undo).');
  } else {
    state.fixed = picks;
    triggerSliceRefreshWave(changedGrades);
    renderCutEditor();
    setStatus('A / B / C slices randomized (Ctrl+Z to undo).');
  }
  syncNativeSequencer();
}

function undoRandomSlices() {
  if (!state.sliceUndo.length) return;
  var previous = state.sliceUndo.pop();
  state.activeHistoryId = null;
  if (state.playing) {
    state.pendingFixed = cloneFixedSet(previous);
    triggerSliceRefreshWave();
    setStatus('Previous slices queued for next loop.');
  } else {
    state.pendingFixed = null;
    state.fixed = cloneFixedSet(previous);
    triggerSliceRefreshWave();
    setStatus('Previous slice selection restored.');
    syncNativeSequencer();
  }
  renderHistoryPanel();
}

function serialisePatterns() {
  var patterns = [];
  for (var index = 0; index < Math.min(PATTERN_LIMIT, PATTERNS.length); index++) {
    var pattern = PATTERNS[index];
    patterns[index] = pattern ? { name: 'PATTERN ' + (index + 1), steps: pattern.steps.map(cloneStep), fx: normaliseFxSteps(pattern.fx) } : null;
  }
  return JSON.stringify({
    version: 2,
    patterns: patterns,
    fxRacks: state.fxRacks,
    currentPattern: state.pattern,
    customSourceSlot: state.customSourceSlot,
    workingPatternIsCustom: !!state.customPattern,
    workingPattern: clonePattern(activePattern())
  });
}

function saveCustomPattern() {
  if (!state.customPattern) return;
  var slot = Math.max(1, Math.min(PATTERN_LIMIT, parseInt($('patternSlot').value, 10) || state.customSourceSlot));
  PATTERNS[slot - 1] = { name: 'PATTERN ' + slot, steps: state.customPattern.steps.map(cloneStep), fx: normaliseFxSteps(state.customPattern.fx) };
  state.pattern = slot - 1;
  state.customPattern = null;
  $('patternSavePanel').hidden = true;
  renderSequencer();
  if (!emit('savePatterns', { json: serialisePatterns() }))
    setStatus('Pattern ' + slot + ' saved for this session.');
  else
    setStatus('Saving Pattern ' + slot + '…');
}

window.updateTransportContext = function (payload) {
  payload = payload || {};
  state.isStandalone = payload.isStandalone !== false;
  state.hostBpm = Math.max(20, Math.min(400, Number(payload.bpm) || 120));
  $('bpmControl').hidden = !state.isStandalone;
  if (!state.isStandalone)
    $('bpm').value = String(Math.round(state.hostBpm * 100) / 100);

  if (payload.hostPlaying !== undefined) {
    var hostIsPlaying = payload.hostPlaying === true;
    if (state.hostPlaying !== hostIsPlaying) {
      state.hostPlaying = hostIsPlaying;
      var toggleBtn = $('transportToggle');
      if (toggleBtn) toggleBtn.classList.toggle('is-playing', state.playing || hostIsPlaying);
    }
  }

  var nativeStep = Number(payload.nativeSequencerStep);
  if (Number.isFinite(nativeStep) && nativeStep >= 0) {
    if ((nativeStep === 0 || (nativeStep < state.lastNativeStep && state.lastNativeStep > 0)) && (state.pendingFixed || state.pendingPattern !== null || state.pendingMemoryPattern)) {
      applyPending();
      syncNativeSequencer();
    }
    state.lastNativeStep = nativeStep;
    state.lastNativeHalf = Number(payload.nativeSequencerHalf) || 0;
    highlight(nativeStep, state.lastNativeHalf);
  } else if (!state.playing && !state.hostPlaying) {
    state.lastNativeStep = -1;
    state.lastNativeHalf = 0;
    highlight(-1);
  }

  var revision = Number(payload.midiGateRevision);
  if (Number.isFinite(revision) && revision !== state.midiGateRevision) {
    state.midiGateRevision = revision;
    state.midiGate = payload.midiGate === true;
    if (state.midiGate) startMidiPattern(payload);
    else stopMidiPattern();
  }

  var recallRevision = Number(payload.midiRecallRevision);
  if (Number.isFinite(recallRevision) && recallRevision !== state.midiRecallRevision) {
    state.midiRecallRevision = recallRevision;
    var recallSlot = Number(payload.midiRecallSlot);
    if (recallRevision > 0 && recallSlot >= 0 && recallSlot < 4)
      recallHistorySlot(recallSlot, 'MIDI recall 0' + (recallSlot + 1));
  }
};

window.updatePatternPresets = function (payload) {
  var source = payload && Array.isArray(payload.patterns) ? payload.patterns : Array.isArray(payload) ? payload : null;
  if (!source) return;
  if (payload && payload.fxRacks) {
    ['circle','triangle','square'].forEach(function (rackName) {
      if (payload.fxRacks[rackName]) state.fxRacks[rackName] = normaliseFxRack(payload.fxRacks[rackName]);
    });
  }
  for (var i = 0; i < Math.min(PATTERN_LIMIT, source.length); i++) {
    if (!source[i] || !Array.isArray(source[i].steps) || source[i].steps.length !== 16) continue;
    PATTERNS[i] = { name: 'PATTERN ' + (i + 1), steps: source[i].steps.map(normaliseStep), fx: normaliseFxSteps(source[i].fx) };
  }
  if (payload && Number.isFinite(+payload.currentPattern)) {
    var restoredPatternIndex = Math.max(0, Math.min(PATTERN_LIMIT - 1, +payload.currentPattern));
    if (PATTERNS[restoredPatternIndex] && Array.isArray(PATTERNS[restoredPatternIndex].steps))
      state.pattern = restoredPatternIndex;
  }
  state.customPattern = null;
  if (payload && payload.workingPatternIsCustom && payload.workingPattern
      && Array.isArray(payload.workingPattern.steps) && payload.workingPattern.steps.length === 16) {
    state.customPattern = {
      name: 'PATTERN X',
      steps: payload.workingPattern.steps.map(normaliseStep),
      fx: normaliseFxSteps(payload.workingPattern.fx)
    };
    state.customSourceSlot = Math.max(1, Math.min(PATTERN_LIMIT, +payload.customSourceSlot || state.pattern + 1));
  }
  renderSequencer();
  renderFxPanel();
  setStatus('Saved patterns loaded.');
};

window.patternSaveResult = function (result) {
  setStatus(result && result.success ? 'Pattern saved to Documents / Scrap Brain Audio.' : 'Could not save pattern preset.');
};

window.updateSampleData = function (data) {
  if (!data) return;
  pause(true);
  data.peaks = waveformPeaks(data);
  data.peaksCsv = '';
  state.data = data;
  state.heldSource = null;
  state.nodeId = data.nodeId;
  $('emptyState').hidden = true;
  $('analysisPanel').hidden = false;
  $('sampleMeta').hidden = false;
  $('fileName').textContent = (data.name || 'Untitled').toUpperCase();
  $('fileMeta').textContent = (data.duration || 0).toFixed(1) + ' SEC';
  requestAnimationFrame(function () {
    try { analyse(); }
    catch (error) {
      setStatus('Analysis error: ' + (error && error.message ? error.message : 'unknown'));
      console.error(error);
    }
  });
};

function isAudioFileName(fileName) {
  if (!fileName || typeof fileName !== 'string') return false;
  var ext = fileName.toLowerCase().split('.').pop();
  return ['wav', 'mp3', 'flac', 'aiff', 'aif', 'ogg'].indexOf(ext) >= 0;
}

window.updateLicenseStatus = function (payload) {
  if (!payload) return;
  state.isLicensed = payload.isLicensed === true;
  state.registeredKey = payload.registeredKey || '';
  if (!state.isLicensed) {
    setActivationModal(true, true);
  } else {
    setActivationModal(false);
  }
};

window.onLicenseActivationResult = function (res) {
  var msg = $('activationMsg');
  if (res && res.success) {
    if (msg) {
      msg.textContent = 'ACTIVATION SUCCESSFUL';
      msg.className = 'activation-msg success';
    }
    state.isLicensed = true;
    setTimeout(function () {
      setActivationModal(false);
      setStatus('WHORL Activated Successfully.');
    }, 700);
  } else {
    if (msg) {
      msg.textContent = (res && res.message) ? res.message.toUpperCase() : 'INVALID LICENSE KEY';
      msg.className = 'activation-msg error';
    }
  }
};

function setActivationModal(open, isGatekeeper) {
  var modal = $('activationModal');
  var scrim = $('activationScrim');
  if (!modal || !scrim) return;
  var lockMode = isGatekeeper === true || (!state.isLicensed && open);
  modal.classList.toggle('gatekeeper', lockMode);
  modal.classList.toggle('open', open);
  scrim.classList.toggle('open', open);
  modal.setAttribute('aria-hidden', open ? 'false' : 'true');
  scrim.setAttribute('aria-hidden', open ? 'false' : 'true');
  if (open) {
    var input = $('licenseInput');
    var msg = $('activationMsg');
    if (msg) { msg.textContent = ''; msg.className = 'activation-msg'; }
    if (input) {
      input.value = '';
      setTimeout(function () { input.focus(); }, 120);
    }
  }
}

function submitLicenseKey() {
  var input = $('licenseInput');
  if (!input) return;
  var key = input.value.trim().toUpperCase();
  if (!key) {
    var msg = $('activationMsg');
    if (msg) { msg.textContent = 'PLEASE ENTER A KEY'; msg.className = 'activation-msg error'; }
    return;
  }
  var msg = $('activationMsg');
  if (msg) { msg.textContent = 'VALIDATING...'; msg.className = 'activation-msg'; }
  emit('activateLicense', { key: key });
}

function fallbackFile(file) {
  if (!file) return;
  var name = file.name || 'Sample';
  if (!isAudioFileName(name)) {
    setStatus('Only audio files are supported (.wav, .mp3, .flac, .aiff, .ogg)');
    return;
  }
  var reader = new FileReader();
  reader.onload = function (event) {
    if (!event.target || !event.target.result) return;
    var resultStr = String(event.target.result);
    var base64 = resultStr.indexOf(',') >= 0 ? resultStr.split(',')[1] : resultStr;
    if (base64) {
      emit('sampleData', { nodeId: 'sample_' + Date.now(), name: name, data: base64 });
    }
  };
  reader.readAsDataURL(file);
}

function setMainMenu(open) {
  var menu = $('mainMenu');
  if (!menu) return;
  menu.classList.toggle('open', open);
  menu.setAttribute('aria-hidden', open ? 'false' : 'true');
  $('menuButton').setAttribute('aria-expanded', open ? 'true' : 'false');
}

function setSettingsPanel(open) {
  $('settingsPanel').classList.toggle('open', open);
  $('settingsScrim').classList.toggle('open', open);
  $('settingsPanel').setAttribute('aria-hidden', open ? 'false' : 'true');
  $('settingsScrim').setAttribute('aria-hidden', open ? 'false' : 'true');
}

function applyPalette(name, persist) {
  var allowed = ['ochre', 'electric', 'earth', 'sage'];
  if (name === 'crimson' || name === 'obsidian') name = 'ochre';
  if (allowed.indexOf(name) < 0) name = 'ochre';
  document.documentElement.setAttribute('data-palette', name);
  invalidateThemeColourCache();
  if ($('themeSelect')) $('themeSelect').value = name;
  if (persist !== false) {
    try { localStorage.setItem('microSamplerPalette', name); } catch (error) {}
  }
  if (state.data) renderCircular();
}

function applyWindowScale(value, persist, notifyNative) {
  var allowed = [0.7, 0.85, 1, 1.2, 1.4];
  value = Number(value);
  if (allowed.indexOf(value) < 0) value = 1;
  state.windowScale = value;
  $('windowSize').value = String(value);
  document.documentElement.style.setProperty('--ui-scale', String(value));
  if (persist !== false) {
    try { localStorage.setItem('microSamplerWindowScale', String(value)); } catch (error) {}
  }
  if (notifyNative !== false) emit('setWindowScale', { scale: value });
}

function applySilenceMode(mode, persist) {
  state.silenceMode = mode === 'silence' ? 'silence' : 'texture';
  $('silenceMode').value = state.silenceMode;
  if (persist !== false) {
    try { localStorage.setItem('microSamplerSilenceMode', state.silenceMode); } catch (error) {}
  }
  syncNativeSequencer();
}

function applyTransientModel(model, persist) {
  state.transientModel = model === 'II' ? 'II' : 'I';
  $('transientModel').value = state.transientModel;
  if (persist !== false) {
    try { localStorage.setItem('microSamplerTransientModel', state.transientModel); } catch (error) {}
  }
  if (state.data) {
    analyse();
    setStatus('Transient Model ' + state.transientModel + ' applied.');
  }
}

function applyVelocityCurve(mode, persist) {
  var allowed = ['off', 'light', 'full'];
  if (allowed.indexOf(mode) < 0) mode = 'full';
  state.velocityCurve = mode;
  $('velocityCurve').value = mode;
  if (persist !== false) {
    try { localStorage.setItem('microSamplerVelocityCurve', mode); } catch (error) {}
  }
  emit('setSetting', { key: 'velocityCurve', value: mode });
}

function applyCrossfadeLength(ms, persist) {
  ms = Number(ms);
  var allowed = [4, 8, 12, 20];
  if (allowed.indexOf(ms) < 0) ms = 12;
  state.crossfadeMs = ms;
  $('crossfadeLength').value = String(ms);
  if (persist !== false) {
    try { localStorage.setItem('microSamplerCrossfadeMs', String(ms)); } catch (error) {}
  }
  emit('setSetting', { key: 'crossfadeMs', value: ms });
}

function applyOutputLimiter(mode, persist) {
  state.outputLimiter = mode === 'off' ? 'off' : 'on';
  $('outputLimiter').value = state.outputLimiter;
  if (persist !== false) {
    try { localStorage.setItem('microSamplerOutputLimiter', state.outputLimiter); } catch (error) {}
  }
  emit('setSetting', { key: 'outputLimiter', value: state.outputLimiter === 'on' ? 1 : 0 });
}

function resetAllDefaults() {
  applyPalette('ochre');
  applyWindowScale(1);
  applySilenceMode('texture');
  applyTransientModel('I');
  applyVelocityCurve('full');
  applyCrossfadeLength(12);
  applyOutputLimiter('on');
  setStatus('All settings reset to defaults.');
}

function restoreSettings() {
  try {
    var savedPalette = localStorage.getItem('microSamplerPalette') || 'ochre';
    if (savedPalette === 'crimson' || savedPalette === 'obsidian') savedPalette = 'ochre';
    applyPalette(savedPalette, false);
    applyWindowScale(localStorage.getItem('microSamplerWindowScale') || 1, false, false);
    applySilenceMode(localStorage.getItem('microSamplerSilenceMode') || 'texture', false);
    applyTransientModel(localStorage.getItem('microSamplerTransientModel') || 'I', false);
    applyVelocityCurve(localStorage.getItem('microSamplerVelocityCurve') || 'full', false);
    applyCrossfadeLength(localStorage.getItem('microSamplerCrossfadeMs') || 12, false);
    applyOutputLimiter(localStorage.getItem('microSamplerOutputLimiter') || 'on', false);
  } catch (error) {}
}

function clamp01(value) { return Math.max(0, Math.min(1, Number(value) || 0)); }

function normaliseFxRack(source) {
  source = source || {};
  return {
    distortOn: source.distortOn !== false,
    distortAmount: clamp01(source.distortAmount),
    distortTone: source.distortTone == null ? 0.5 : clamp01(source.distortTone),
    distortTypeV2: Math.max(0, Math.min(4, parseInt(source.distortTypeV2, 10) || 0)),
    delayOn: source.delayOn !== false,
    delayAmount: clamp01(source.delayAmount),
    delayFeedback: source.delayFeedback == null ? 0.28 : clamp01(source.delayFeedback),
    delayFilter: source.delayFilter == null ? 0.5 : clamp01(source.delayFilter),
    delayPingPong: source.delayPingPong === true,
    delayTimeV2: source.delayTimeV2 == null ? 5 : Math.max(0, Math.min(8, parseInt(source.delayTimeV2, 10) || 0)),
    autoPanOn: source.autoPanOn !== false,
    autoPanSpread: clamp01(source.autoPanSpread == null ? source.panSpread : source.autoPanSpread),
    autoPanShape: Math.max(0, Math.min(3, parseInt(source.autoPanShape, 10) || 0)),
    autoPanRate: source.autoPanRate == null ? 2 : Math.max(0, Math.min(4, parseInt(source.autoPanRate, 10) || 0)),
    reverseOn: source.reverseOn === true,
    reverseLength: (source.reverseLength === true || source.reverseLength === 1 || source.reverseLength === '1') ? 1 : 0,
    tapeStopOn: source.tapeStopOn === true,
    tapeStopSpeed: source.tapeStopSpeed == null ? 0.45 : clamp01(source.tapeStopSpeed),
    filterOn: source.filterOn !== false,
    filterAmount: clamp01(source.filterAmount),
    filterResonance: source.filterResonance == null ? 0.15 : clamp01(source.filterResonance),
    filterType: Math.max(0, Math.min(3, parseInt(source.filterType, 10) || 0)),
    filterSlope: Math.max(0, Math.min(1, parseInt(source.filterSlope, 10) || 0)),
    reverbOn: source.reverbOn === true,
    reverbMix: source.reverbMix == null ? 0.35 : clamp01(source.reverbMix),
    reverbDecay: source.reverbDecay == null ? 0.50 : clamp01(source.reverbDecay),
    reverbTone: source.reverbTone == null ? 0.55 : clamp01(source.reverbTone),
    reverbSize: source.reverbSize == null ? 1 : Math.max(0, Math.min(2, parseInt(source.reverbSize, 10) || 0)),
    fxOrder: normaliseFxOrder(source.fxOrder)
  };
}

function currentFxRack() { return state.fxRacks[state.editingRack]; }

var fxReorderDrag = null;

function applyFxModuleOrderDom(order) {
  if (fxReorderDrag) return;
  var body = $('fxBody');
  if (!body) return;
  var clean = normaliseFxOrder(order);
  var currentNodes = Array.prototype.slice.call(body.querySelectorAll(':scope > .fx-module'));
  var alreadyOrdered = currentNodes.length === clean.length && currentNodes.every(function (el, idx) {
    return el.getAttribute('data-module') === clean[idx];
  });
  if (alreadyOrdered) return;
  var map = {};
  currentNodes.forEach(function (el) { map[el.getAttribute('data-module')] = el; });
  clean.forEach(function (name) {
    if (map[name]) body.appendChild(map[name]);
  });
}

function updateSingleKnobDom(knob, rawValue) {
  if (!knob) return;
  var value = clamp01(rawValue);
  var displayValue = Math.round(value * 100);
  knob.setAttribute('aria-valuemin', '0');
  knob.setAttribute('aria-valuemax', '100');
  knob.setAttribute('aria-valuenow', String(displayValue));
  knob.setAttribute('aria-valuetext', displayValue + '%');
  knob.style.setProperty('--knob-level', (value * 270).toFixed(2) + 'deg');
  var needle = knob.querySelector('i');
  if (needle) needle.style.transform = 'rotate(' + (-135 + value * 270).toFixed(2) + 'deg)';
}

function renderFxPanel() {
  var rack = currentFxRack();
  if (!rack || !$('fxRackSelector')) return;
  applyFxModuleOrderDom(rack.fxOrder);
  Array.prototype.forEach.call($('fxRackSelector').querySelectorAll('[data-rack]'), function (button) {
    var selected = button.getAttribute('data-rack') === state.editingRack;
    button.classList.toggle('selected', selected);
    button.setAttribute('aria-selected', selected ? 'true' : 'false');
  });
  Array.prototype.forEach.call($('fxPanel').querySelectorAll('.knob'), function (knob) {
    updateSingleKnobDom(knob, rack[knob.getAttribute('data-param')]);
  });
  Array.prototype.forEach.call($('fxPanel').querySelectorAll('.choice-group'), function (group) {
    var value = String(rack[group.getAttribute('data-param')]);
    Array.prototype.forEach.call(group.querySelectorAll('[data-value]'), function (button) {
      button.classList.toggle('selected', button.getAttribute('data-value') === value);
    });
  });

  // Power on/off buttons & module bypassed states
  var toggleDefs = [
    { id: 'distortToggle', prop: 'distortOn' },
    { id: 'delayToggle', prop: 'delayOn' },
    { id: 'autoPanToggle', prop: 'autoPanOn' },
    { id: 'reverseToggle', prop: 'reverseOn' },
    { id: 'tapeStopToggle', prop: 'tapeStopOn' },
    { id: 'filterToggle', prop: 'filterOn' },
    { id: 'reverbToggle', prop: 'reverbOn' }
  ];
  toggleDefs.forEach(function (def) {
    var btn = $(def.id);
    var isOn = !!rack[def.prop];
    if (btn) {
      btn.classList.toggle('active', isOn);
      btn.setAttribute('aria-pressed', isOn ? 'true' : 'false');
      var sec = btn.closest('.fx-module');
      if (sec) sec.classList.toggle('bypassed', !isOn);
    }
  });

  $('delayPingPong').classList.toggle('active', rack.delayPingPong);
  $('delayPingPong').setAttribute('aria-pressed', rack.delayPingPong ? 'true' : 'false');
  var timeBtn = $('delayTimeCycle');
  if (timeBtn) {
    var delayTimeLabelsV2 = ['1/32', '1/16T', '1/16', '1/8T', '1/16.', '1/8', '1/8.', '1/4', '1/2'];
    timeBtn.textContent = delayTimeLabelsV2[rack.delayTimeV2] || '1/8';
  }
  var distV2Btn = $('distortTypeV2Cycle');
  if (distV2Btn) distV2Btn.textContent = ['TANH', 'ATAN', 'HARD', 'RECT', 'FOLD'][rack.distortTypeV2] || 'TANH';
  var panShapeBtn = $('autoPanShapeCycle');
  if (panShapeBtn) panShapeBtn.textContent = ['SIN', 'TRI', 'SAW', 'SQR'][rack.autoPanShape] || 'SIN';
  var panRateBtn = $('autoPanRateCycle');
  if (panRateBtn) panRateBtn.textContent = ['1/16', '1/8', '1/4', '1/2', '1/1'][rack.autoPanRate] || '1/4';
  var filtTypeBtn = $('filterTypeCycle');
  if (filtTypeBtn) filtTypeBtn.textContent = ['LP', 'HP', 'BP', 'NOTCH'][rack.filterType] || 'LP';
  var filtSlopeBtn = $('filterSlopeCycle');
  if (filtSlopeBtn) filtSlopeBtn.textContent = rack.filterSlope === 1 ? '24dB' : '12dB';
  var revSizeBtn = $('reverbSizeCycle');
  if (revSizeBtn) revSizeBtn.textContent = ['SMALL', 'MED', 'LARGE'][rack.reverbSize] || 'MED';
}

var fxCanvasEngine = {
  active: false,
  animId: null,
  lastTick: 0,
  stepInterval: 1000 / 12, // 12 FPS Spider-Verse stylized kinetic cadence
  delayDots: [],
  delayFlashes: [],
  tapeSpringPos: 0,
  tapeSpringVel: 0,
  tapeAngle: 0,
  revOffset: 0,
  distortPhase: 0,
  panPhase: 0,

  // Smoothed animation parameters for dynamic organic lag on knob turns
  smooth: {
    distortAmt: 0,
    delayAmt: 0,
    delayFb: 0.28,
    delayFilt: 0,
    panSpread: 0,
    filterAmt: 0,
    tapeSpeed: 0.45
  },

  updateSmoothParams: function (rack) {
    var lerp = 0.22; // Smooth lag coefficient
    var isDistortOn = rack.distortOn !== false;
    var isDelayOn = rack.delayOn !== false;
    var isPanOn = rack.autoPanOn !== false;
    var isFilterOn = rack.filterOn !== false;

    var targetDistort = isDistortOn ? clamp01(rack.distortAmount) : 0;
    var targetDelay = isDelayOn ? clamp01(rack.delayAmount) : 0;
    var targetFb = clamp01(rack.delayFeedback);
    var targetFilt = clamp01(rack.delayFilter);
    var targetPan = isPanOn ? clamp01(rack.autoPanSpread) : 0;
    var targetFilter = isFilterOn ? clamp01(rack.filterAmount) : 0;
    var targetTapeSpeed = clamp01(rack.tapeStopSpeed);

    this.smooth.distortAmt += (targetDistort - this.smooth.distortAmt) * lerp;
    this.smooth.delayAmt += (targetDelay - this.smooth.delayAmt) * lerp;
    this.smooth.delayFb += (targetFb - this.smooth.delayFb) * lerp;
    this.smooth.delayFilt += (targetFilt - this.smooth.delayFilt) * lerp;
    this.smooth.panSpread += (targetPan - this.smooth.panSpread) * lerp;
    this.smooth.filterAmt += (targetFilter - this.smooth.filterAmt) * lerp;
    this.smooth.tapeSpeed += (targetTapeSpeed - this.smooth.tapeSpeed) * lerp;
  },

  initDelayDots: function (count) {
    if (this.delayDots.length === count) return;
    this.delayDots = [];
    for (var i = 0; i < count; i++) {
      var angle = Math.random() * Math.PI * 2;
      var spd = 3.2; // Snappy, kinetic delay bouncing speed
      this.delayDots.push({
        x: 14 + Math.random() * 60,
        y: 14 + Math.random() * 60,
        vx: Math.cos(angle) * spd,
        vy: Math.sin(angle) * spd,
        trail: []
      });
    }
  }
};

function renderFxCanvases(time) {
  var panel = $('fxPanel');
  if (!panel || !panel.classList.contains('open')) {
    fxCanvasEngine.active = false;
    return;
  }

  var rack = currentFxRack();
  if (!rack) return;

  var now = (typeof time === 'number') ? time : performance.now();
  var shouldTick = (now - fxCanvasEngine.lastTick >= fxCanvasEngine.stepInterval);
  if (shouldTick) {
    fxCanvasEngine.lastTick = now;
  }

  // Update dynamic smoothed parameters for smooth lag response
  fxCanvasEngine.updateSmoothParams(rack);

  var accent = themeColour('--accent', '#a87800');
  var accentStrong = themeColour('--accent-strong', '#c28d00');
  var muted = themeColour('--muted', '#877338');

  var effects = (state.lastNativeStep >= 0) ? effectsForStep(state.lastNativeStep) : null;

  // 1. DISTORT CANVAS (Spider-Verse quantized stepped punk polygon with dynamic smoothing)
  var cDistort = $('canvasDistort');
  if (cDistort) {
    var ctxD = cDistort.getContext('2d');
    ctxD.clearRect(0, 0, 88, 88);
    var dAmt = fxCanvasEngine.smooth.distortAmt;
    var dType = Number(rack.distortType) || 0;
    var dFiring = !!(effects && effects.distortAmount > 0.05);

    if (shouldTick) {
      fxCanvasEngine.distortPhase += (0.15 + dAmt * 0.25);
    }

    if (dAmt <= 0.001) {
      // Pristine central dot
      ctxD.beginPath();
      ctxD.arc(44, 44, 4.5, 0, Math.PI * 2);
      ctxD.fillStyle = dFiring ? accentStrong : accent;
      ctxD.fill();
    } else {
      // Continuous, silky-smooth transition from central dot to punk geometry
      var numPts = Math.min(16, Math.max(4, Math.floor(4 + dAmt * 11)));
      var expansion = Math.pow(dAmt, 1.35) * 32;
      var coreR = Math.max(2.2, 4.5 - dAmt * 2);
      var lineAlpha = Math.min(1, Math.max(0, dAmt * 2.5));

      var pts = [];
      for (var i = 0; i < numPts; i++) {
        var baseAng = (i / numPts) * Math.PI * 2 + fxCanvasEngine.distortPhase * (i % 2 ? 1 : -0.7);
        var r = coreR;
        if (dType === 0) {
          // HARD: Sharp jagged angular jumps
          r = coreR + expansion * ((i * 3) % 4 === 0 ? 1.25 : 0.3);
        } else if (dType === 1) {
          // TUBE: Warm asymmetrical harmonic lobe
          r = coreR + expansion * (0.55 + 0.45 * Math.sin(2 * baseAng + fxCanvasEngine.distortPhase));
        } else {
          // FOLD: Wavefolding loops
          r = coreR + expansion * Math.abs(Math.cos(2.5 * baseAng));
        }
        if (dFiring) r += (Math.random() - 0.5) * 5;
        pts.push({ x: 44 + Math.cos(baseAng) * r, y: 44 + Math.sin(baseAng) * r });
      }

      // Draw connecting polygon lines
      if (lineAlpha > 0.01) {
        ctxD.beginPath();
        ctxD.moveTo(pts[0].x, pts[0].y);
        for (var p = 1; p < pts.length; p++) ctxD.lineTo(pts[p].x, pts[p].y);
        ctxD.closePath();
        ctxD.strokeStyle = accent;
        ctxD.globalAlpha = lineAlpha * 0.85;
        ctxD.lineWidth = 1.2;
        ctxD.stroke();
        ctxD.globalAlpha = 1;
      }

      // Draw satellite vertex dots
      var satDotR = Math.max(1.2, 2.5 * Math.min(1, dAmt * 3));
      ctxD.fillStyle = dFiring ? accentStrong : accent;
      for (var p = 0; p < pts.length; p++) {
        ctxD.beginPath();
        ctxD.arc(pts[p].x, pts[p].y, satDotR, 0, Math.PI * 2);
        ctxD.globalAlpha = lineAlpha;
        ctxD.fill();
      }
      ctxD.globalAlpha = 1;

      // Center core dot
      ctxD.beginPath();
      ctxD.arc(44, 44, coreR, 0, Math.PI * 2);
      ctxD.fillStyle = dFiring ? accentStrong : accent;
      ctxD.fill();
    }
  }

  // 2. DELAY CANVAS (Smoothed visibility & parameter lag)
  var cDelay = $('canvasDelay');
  if (cDelay) {
    var ctxDel = cDelay.getContext('2d');
    ctxDel.clearRect(0, 0, 88, 88);
    var delTime = Number(rack.delayTime) || 0;
    var delAmt = fxCanvasEngine.smooth.delayAmt;
    var delFb = fxCanvasEngine.smooth.delayFb;
    var delFilt = fxCanvasEngine.smooth.delayFilt;
    var delFiring = !!(effects && effects.delayAmount > 0.05);

    var targetCount = [10, 6, 2, 8, 4, 1][delTime] || 4;
    fxCanvasEngine.initDelayDots(targetCount);

    var trailLen = Math.floor(1 + delFb * 8);
    var dotRadius = Math.max(2.2, 3.4 - targetCount * 0.1);
    var visAlpha = Math.min(1, Math.max(0, delAmt * 1.15));

    if (visAlpha > 0.02) {
      for (var i = 0; i < fxCanvasEngine.delayDots.length; i++) {
        var d = fxCanvasEngine.delayDots[i];
        if (shouldTick) {
          d.x += d.vx;
          d.y += d.vy;

          var hit = false;
          if (d.x <= 6) { d.x = 6; d.vx = Math.abs(d.vx); hit = true; }
          else if (d.x >= 82) { d.x = 82; d.vx = -Math.abs(d.vx); hit = true; }
          if (d.y <= 6) { d.y = 6; d.vy = Math.abs(d.vy); hit = true; }
          else if (d.y >= 82) { d.y = 82; d.vy = -Math.abs(d.vy); hit = true; }

          if (hit) fxCanvasEngine.delayFlashes.push({ x: d.x, y: d.y, life: 6 });

          d.trail.push({ x: d.x, y: d.y });
          if (d.trail.length > trailLen) d.trail.shift();
        }

        // Ghost trails
        for (var t = 0; t < d.trail.length - 1; t++) {
          var pt = d.trail[t];
          var alpha = (t + 1) / d.trail.length * (0.2 + delFb * 0.45) * visAlpha;
          ctxDel.beginPath();
          ctxDel.arc(pt.x, pt.y, dotRadius * 0.7, 0, Math.PI * 2);
          ctxDel.fillStyle = accent;
          ctxDel.globalAlpha = alpha;
          ctxDel.fill();
        }
        ctxDel.globalAlpha = 1;

        // Main dot
        ctxDel.beginPath();
        ctxDel.arc(d.x, d.y, dotRadius + (delFilt > 0.2 ? (delFilt * 1.4) : 0), 0, Math.PI * 2);
        ctxDel.fillStyle = delFiring ? accentStrong : accent;
        ctxDel.globalAlpha = visAlpha;
        ctxDel.fill();
        ctxDel.globalAlpha = 1;
      }

      // Boundary collision impact ripples
      for (var f = fxCanvasEngine.delayFlashes.length - 1; f >= 0; f--) {
        var flash = fxCanvasEngine.delayFlashes[f];
        var fRad = 2.5 + (6 - flash.life) * 1.8;
        ctxDel.beginPath();
        ctxDel.arc(flash.x, flash.y, fRad, 0, Math.PI * 2);
        ctxDel.strokeStyle = accentStrong;
        ctxDel.lineWidth = 1;
        ctxDel.globalAlpha = (flash.life / 6) * visAlpha;
        ctxDel.stroke();
        ctxDel.globalAlpha = 1;
        if (shouldTick) {
          flash.life--;
          if (flash.life <= 0) fxCanvasEngine.delayFlashes.splice(f, 1);
        }
      }
    } else {
      // Subtle single center dot when Amount = 0
      ctxDel.beginPath();
      ctxDel.arc(44, 44, 2.5, 0, Math.PI * 2);
      ctxDel.fillStyle = muted;
      ctxDel.globalAlpha = 0.25;
      ctxDel.fill();
      ctxDel.globalAlpha = 1;
    }
  }

  // 3. AUTO PAN CANVAS (Smoothed spread with dynamic lag)
  var cAutoPan = $('canvasAutoPan');
  if (cAutoPan) {
    var ctxP = cAutoPan.getContext('2d');
    ctxP.clearRect(0, 0, 88, 88);
    var spread = fxCanvasEngine.smooth.panSpread;
    var panFiring = !!(effects && effects.autoPanSpread > 0.05);

    var sep = spread * 30;
    var leftX = 44 - sep;
    var rightX = 44 + sep;

    if (spread <= 0.02) {
      ctxP.beginPath();
      ctxP.arc(44, 44, 5, 0, Math.PI * 2);
      ctxP.fillStyle = panFiring ? accentStrong : accent;
      ctxP.fill();
    } else {
      ctxP.beginPath();
      ctxP.moveTo(leftX, 44);
      ctxP.lineTo(rightX, 44);
      ctxP.strokeStyle = muted;
      ctxP.lineWidth = 1;
      ctxP.setLineDash([2, 3]);
      ctxP.stroke();
      ctxP.setLineDash([]);

      ctxP.beginPath();
      ctxP.arc(leftX, 44, 3.8, 0, Math.PI * 2);
      ctxP.arc(rightX, 44, 3.8, 0, Math.PI * 2);
      ctxP.fillStyle = accent;
      ctxP.fill();

      if (shouldTick) {
        fxCanvasEngine.panPhase += 0.18;
      }
      var swingX = 44 + Math.sin(fxCanvasEngine.panPhase) * sep;
      ctxP.beginPath();
      ctxP.arc(swingX, 44, 3, 0, Math.PI * 2);
      ctxP.fillStyle = accentStrong;
      ctxP.fill();
    }
  }

  // 4. REVERSE CANVAS (Quantized stepped horizontal marching dots)
  var cRev = $('canvasReverse');
  if (cRev) {
    var ctxR = cRev.getContext('2d');
    ctxR.clearRect(0, 0, 88, 88);
    var isRev = !!rack.reverseOn;
    var revHalf = Number(rack.reverseLength) === 1;

    var dir = isRev ? -1.8 : 1.8;
    if (revHalf) dir *= 1.3;

    if (shouldTick) {
      fxCanvasEngine.revOffset = (fxCanvasEngine.revOffset + dir + 8800) % 20;
    }

    var rows = [22, 37, 51, 66];
    for (var r = 0; r < rows.length; r++) {
      var y = rows[r];
      for (var col = -1; col < 6; col++) {
        var x = col * 20 + fxCanvasEngine.revOffset + (r % 2 ? 10 : 0);
        if (x >= 2 && x <= 86) {
          var edgeAlpha = Math.min(1, Math.max(0, (x - 4) / 10), Math.max(0, (84 - x) / 10));
          ctxR.beginPath();
          ctxR.arc(x, y, 2.8, 0, Math.PI * 2);
          ctxR.fillStyle = isRev ? accentStrong : accent;
          ctxR.globalAlpha = (isRev ? 0.95 : 0.65) * edgeAlpha;
          ctxR.fill();
        }
      }
    }
    ctxR.globalAlpha = 1;
  }

  // 5. TAPE STOP CANVAS (Bouncy Elastic Spring-Damper Physics)
  var cTape = $('canvasTapeStop');
  if (cTape) {
    var ctxT = cTape.getContext('2d');
    ctxT.clearRect(0, 0, 88, 88);
    var tapeOn = !!rack.tapeStopOn;
    var tapeFiring = !!(effects && effects.tapeStopOn);
    var stopSpeed = fxCanvasEngine.smooth.tapeSpeed;
    var isStopping = tapeOn || tapeFiring;

    // Physical Spring-Damper calculation: F = -k*(x - target) - c*v
    var targetSag = isStopping ? 1.0 : 0.0;
    var springStiff = 0.22 + (1 - stopSpeed) * 0.12; // Spring stiffness k
    var springDamp = 0.74; // Damping ratio c (creates organic bouncy overshoot)
    var springForce = (targetSag - fxCanvasEngine.tapeSpringPos) * springStiff;
    fxCanvasEngine.tapeSpringVel = (fxCanvasEngine.tapeSpringVel + springForce) * springDamp;
    fxCanvasEngine.tapeSpringPos += fxCanvasEngine.tapeSpringVel;

    // Spool rotation slows down as spring drops
    var runSpeed = Math.max(0, 1 - fxCanvasEngine.tapeSpringPos) * (0.2 + stopSpeed * 0.25);
    if (shouldTick) {
      fxCanvasEngine.tapeAngle += runSpeed;
    }

    var spoolL_X = 26;
    var spoolR_X = 62;
    var spoolY = 28;

    // Draw left spool satellite dots
    for (var k = 0; k < 3; k++) {
      var ang = fxCanvasEngine.tapeAngle + k * (Math.PI * 2 / 3);
      var ox = spoolL_X + Math.cos(ang) * 8;
      var oy = spoolY + Math.sin(ang) * 8;
      ctxT.beginPath();
      ctxT.arc(ox, oy, 2.2, 0, Math.PI * 2);
      ctxT.fillStyle = accent;
      ctxT.globalAlpha = 0.75;
      ctxT.fill();
    }

    // Draw right spool satellite dots
    for (var k = 0; k < 3; k++) {
      var ang = fxCanvasEngine.tapeAngle + k * (Math.PI * 2 / 3);
      var ox = spoolR_X + Math.cos(ang) * 8;
      var oy = spoolY + Math.sin(ang) * 8;
      ctxT.beginPath();
      ctxT.arc(ox, oy, 2.2, 0, Math.PI * 2);
      ctxT.fillStyle = accent;
      ctxT.globalAlpha = 0.75;
      ctxT.fill();
    }
    ctxT.globalAlpha = 1;

    // Bouncy Elastic Spring Ribbon (7 dots with spring coil sag)
    var tapeBaseY = 46;
    var sagDrop = fxCanvasEngine.tapeSpringPos * 30;
    var numRibbonDots = 7;

    // Spring curve connection
    ctxT.beginPath();
    for (var i = 0; i < numRibbonDots; i++) {
      var rx = 14 + (i / (numRibbonDots - 1)) * 60;
      var midFactor = Math.sin((i / (numRibbonDots - 1)) * Math.PI);
      var ry = tapeBaseY + midFactor * sagDrop;
      if (i === 0) ctxT.moveTo(rx, ry);
      else ctxT.lineTo(rx, ry);
    }
    ctxT.strokeStyle = muted;
    ctxT.lineWidth = 1.1;
    ctxT.setLineDash([2, 3]);
    ctxT.stroke();
    ctxT.setLineDash([]);

    // Spring dots
    for (var i = 0; i < numRibbonDots; i++) {
      var rx = 14 + (i / (numRibbonDots - 1)) * 60;
      var midFactor = Math.sin((i / (numRibbonDots - 1)) * Math.PI);
      var ry = tapeBaseY + midFactor * sagDrop;
      ctxT.beginPath();
      ctxT.arc(rx, ry, (i === 3 ? 3.4 : 2.4), 0, Math.PI * 2);
      ctxT.fillStyle = (isStopping && i === 3) ? accentStrong : accent;
      ctxT.fill();
    }
  }

  // 6. FILTER CANVAS (Dot matrix low-pass spectrum cutoff with dynamic lag)
  var cFilter = $('canvasFilter');
  if (cFilter) {
    var ctxF = cFilter.getContext('2d');
    ctxF.clearRect(0, 0, 88, 88);
    var fAmt = fxCanvasEngine.smooth.filterAmt;
    var filtFiring = !!(effects && effects.filterAmount > 0.05);

    var cutoffY = 14 + fAmt * 58;

    for (var col = 0; col < 6; col++) {
      var x = 14 + col * 12;
      for (var row = 0; row < 6; row++) {
        var y = 14 + row * 12;
        var inPassband = y >= cutoffY - 4;
        var isNearCutoff = Math.abs(y - cutoffY) < 6;

        ctxF.beginPath();
        var dotR = inPassband ? (isNearCutoff ? 3.4 : 2.5) : 1.4;
        ctxF.arc(x, y, dotR, 0, Math.PI * 2);
        if (inPassband) {
          ctxF.fillStyle = (filtFiring && isNearCutoff) ? accentStrong : accent;
          ctxF.globalAlpha = 0.92;
        } else {
          ctxF.fillStyle = muted;
          ctxF.globalAlpha = 0.08;
        }
        ctxF.fill();
      }
    }
    ctxF.globalAlpha = 1;
  }

  // 7. REVERB canvas
  var cvR = $('canvasReverb');
  if (cvR) {
    var ctxR = cvR.getContext('2d');
    ctxR.clearRect(0, 0, 88, 88);
    var rMix = rack.reverbOn ? clamp01(rack.reverbMix) : 0;
    var rDec = clamp01(rack.reverbDecay);
    ctxR.strokeStyle = themeColour('--accent', '#a87800');
    ctxR.lineWidth = 1.5;
    for (var ri = 0; ri < 6; ri++) {
      var phase = ((fxCanvasEngine.distortPhase * 0.22 + ri / 6) % 1);
      var rad = 6 + phase * (18 + rDec * 18);
      ctxR.globalAlpha = Math.max(0.08, (1 - phase) * (0.25 + rMix * 0.75));
      ctxR.beginPath();
      ctxR.arc(44, 44, rad, 0, Math.PI * 2);
      ctxR.stroke();
    }
    ctxR.globalAlpha = 1;
  }

  if (fxCanvasEngine.active) {
    fxCanvasEngine.animId = requestAnimationFrame(renderFxCanvases);
  }
}

function startFxCanvasAnimation() {
  if (fxCanvasEngine.active) return;
  fxCanvasEngine.active = true;
  fxCanvasEngine.animId = requestAnimationFrame(renderFxCanvases);
}

function stopFxCanvasAnimation() {
  fxCanvasEngine.active = false;
  if (fxCanvasEngine.animId) cancelAnimationFrame(fxCanvasEngine.animId);
}

function persistFxRacks() {
  emit('savePatterns', { json: serialisePatterns() });
  syncNativeSequencer();
}

var FX_CHOICE_MAX = {
  distortTypeV2: 4,
  delayTimeV2: 8,
  autoPanShape: 3,
  autoPanRate: 4,
  reverseLength: 1,
  filterType: 3,
  filterSlope: 1,
  reverbSize: 2
};
var FX_BOOL_PARAMS = {
  distortOn: true,
  delayOn: true, delayPingPong: true,
  autoPanOn: true,
  reverseOn: true,
  tapeStopOn: true,
  filterOn: true,
  reverbOn: true
};

function fxParameterNormalised(param, value) {
  if (FX_CHOICE_MAX[param] != null) return Math.max(0, Math.min(1, (Number(value) || 0) / FX_CHOICE_MAX[param]));
  if (FX_BOOL_PARAMS[param]) return value ? 1 : 0;
  return clamp01(value);
}

function pushFxParameter(rack, param) {
  if (!state.fxRacks[rack] || param === 'fxOrder') return;
  emit('setFxParameter', { id: rack + '_' + param, value: fxParameterNormalised(param, state.fxRacks[rack][param]) });
}

function pushFxOrder(rack) {
  if (!state.fxRacks[rack]) return;
  state.fxRacks[rack].fxOrder = normaliseFxOrder(state.fxRacks[rack].fxOrder);
  emit('setFxOrder', { rack: rack, order: state.fxRacks[rack].fxOrder });
}

function syncAllFxParameters() {
  ['circle','triangle','square'].forEach(function (rack) {
    Object.keys(state.fxRacks[rack]).forEach(function (param) { pushFxParameter(rack, param); });
    pushFxOrder(rack);
  });
}

window.updateAutomatableFx = function (payload) {
  payload = payload || {};
  ['circle','triangle','square'].forEach(function (rack) {
    Object.keys(state.fxRacks[rack]).forEach(function (param) {
      if (param === 'fxOrder') return;
      var key = rack + '_' + param;
      if (!Number.isFinite(Number(payload[key]))) return;
      var value = Number(payload[key]);
      if (FX_CHOICE_MAX[param] != null) value = Math.round(value * FX_CHOICE_MAX[param]);
      else if (FX_BOOL_PARAMS[param]) value = value >= .5;
      state.fxRacks[rack][param] = value;
    });
  });
  if (Number.isFinite(Number(payload.outputGain))) {
    state.outputGainDb = Number(payload.outputGain) * 36 - 24;
    $('outputGain').value = state.outputGainDb.toFixed(1);
    $('outputGain').setAttribute('aria-valuetext', state.outputGainDb.toFixed(1) + ' dB');
    $('outputGainReadout').textContent = Math.abs(state.outputGainDb) < .05 ? '0' : state.outputGainDb.toFixed(1);
    $('peakFill').parentElement.style.setProperty('--gain-position', (((12 - state.outputGainDb) / 36) * 100).toFixed(2) + '%');
  }
  renderFxPanel();
};

window.updateOutputMeter = function (payload) {
  payload = payload || {};
  var peak = Math.max(0, Number(payload.peak) || 0);
  var db = peak > 0.000001 ? 20 * Math.log10(peak) : -60;
  var level = Math.max(0, Math.min(1, (db + 60) / 60));
  $('peakFill').style.setProperty('--peak-level', (level * 100).toFixed(2) + '%');
  $('peakFill').parentElement.style.setProperty('--peak-level', (level * 100).toFixed(2) + '%');
  $('clipIndicator').classList.toggle('active', payload.clip === true);
  $('clipIndicator').title = payload.clip === true ? 'Clipped — click to clear' : 'No clipping';
};

window.updateProjectState = function (payload) { restoreProjectState(payload); };

function setKnobValue(param, value, singleKnobEl) {
  var clamped = clamp01(value);
  currentFxRack()[param] = clamped;
  pushFxParameter(state.editingRack, param);
  if (singleKnobEl) {
    updateSingleKnobDom(singleKnobEl, clamped);
  } else {
    renderFxPanel();
  }
}

function setFxPanel(open) {
  if (open) {
    renderFxPanel();
    startFxCanvasAnimation();
  } else {
    setTimeout(function () {
      if (!$('fxPanel').classList.contains('open')) {
        stopFxCanvasAnimation();
      }
    }, 360);
  }
  $('fxPanel').classList.toggle('open', open);
  $('fxScrim').classList.toggle('open', open);
  $('fxPanel').setAttribute('aria-hidden', open ? 'false' : 'true');
  $('fxScrim').setAttribute('aria-hidden', open ? 'false' : 'true');
}

function setHistoryPanel(open) {
  if (open) renderHistoryPanel();
  $('historyPanel').classList.toggle('open', open);
  $('historyScrim').classList.toggle('open', open);
  $('historyButton').setAttribute('aria-expanded', open ? 'true' : 'false');
  $('historyPanel').setAttribute('aria-hidden', open ? 'false' : 'true');
  $('historyScrim').setAttribute('aria-hidden', open ? 'false' : 'true');
}

function setLicensePanel(open) {
  $('licensePanel').classList.toggle('open', open);
  $('licenseScrim').classList.toggle('open', open);
  $('licensePanel').setAttribute('aria-hidden', open ? 'false' : 'true');
  $('licenseScrim').setAttribute('aria-hidden', open ? 'false' : 'true');
}

$('dropTarget').addEventListener('click', pick);
$('menuButton').addEventListener('click', function (event) {
  event.stopPropagation();
  var menu = $('mainMenu');
  setMainMenu(menu ? !menu.classList.contains('open') : false);
});
document.addEventListener('pointerdown', function (event) {
  var menu = $('mainMenu');
  if (menu && menu.classList.contains('open')) {
    if (!event.target.closest('#mainMenu') && !event.target.closest('#menuButton')) {
      setMainMenu(false);
    }
  }
});
$('menuLoad').addEventListener('click', function () { setMainMenu(false); pick(); });
$('menuSettings').addEventListener('click', function () { setMainMenu(false); setFxPanel(false); setHistoryPanel(false); setLicensePanel(false); setSettingsPanel(true); });
$('menuLicense').addEventListener('click', function () { setMainMenu(false); setFxPanel(false); setHistoryPanel(false); setSettingsPanel(false); setLicensePanel(true); });
$('closeLicense').addEventListener('click', function () { setLicensePanel(false); });
$('licenseScrim').addEventListener('click', function () { setLicensePanel(false); });
$('activationScrim').addEventListener('click', function () {
  if (state.isLicensed) setActivationModal(false);
});
$('btnSubmitLicense').addEventListener('click', submitLicenseKey);

var licenseInp = $('licenseInput');
if (licenseInp) {
  licenseInp.addEventListener('input', function (event) {
    var raw = event.target.value.toUpperCase().replace(/[^A-Z0-9]/g, '');
    if (raw.startsWith('WHORL')) raw = raw.substring(5);
    var formatted = 'WHORL';
    for (var i = 0; i < raw.length && i < 16; i++) {
      if (i % 4 === 0) formatted += '-';
      formatted += raw[i];
    }
    event.target.value = formatted;
  });
  licenseInp.addEventListener('keydown', function (event) {
    if (event.key === 'Enter') submitLicenseKey();
  });
}

window.addEventListener('keydown', function (event) {
  if ((event.ctrlKey || event.metaKey) && event.shiftKey && (event.key === 'L' || event.key === 'l')) {
    event.preventDefault();
    event.stopPropagation();
    var modal = $('activationModal');
    var isOpen = modal && modal.classList.contains('open');
    setActivationModal(!isOpen, false);
  }
});
$('closeSettings').addEventListener('click', function () { setSettingsPanel(false); });
$('settingsScrim').addEventListener('click', function () { setSettingsPanel(false); });
$('themeSelect').addEventListener('change', function (event) { applyPalette(event.target.value); });
$('windowSize').addEventListener('change', function (event) { applyWindowScale(event.target.value); });
$('silenceMode').addEventListener('change', function (event) { applySilenceMode(event.target.value); });
$('transientModel').addEventListener('change', function (event) { applyTransientModel(event.target.value); });
$('velocityCurve').addEventListener('change', function (event) { applyVelocityCurve(event.target.value); });
$('crossfadeLength').addEventListener('change', function (event) { applyCrossfadeLength(event.target.value); });
$('outputLimiter').addEventListener('change', function (event) { applyOutputLimiter(event.target.value); });
$('resetDefaults').addEventListener('click', resetAllDefaults);
$('fxButton').addEventListener('click', function () { setMainMenu(false); setSettingsPanel(false); setHistoryPanel(false); setFxPanel(true); });
$('closeFx').addEventListener('click', function () { setFxPanel(false); });
$('fxScrim').addEventListener('click', function () { setFxPanel(false); });
$('historyButton').addEventListener('click', function () {
  var open = !$('historyPanel').classList.contains('open');
  setMainMenu(false);
  setSettingsPanel(false);
  setFxPanel(false);
  setHistoryPanel(open);
});
$('saveSliceSet').addEventListener('click', saveCurrentSliceSet);
$('waveform').addEventListener('click', function (event) {
  var slice = event.target.closest('[data-slice-grade]');
  if (slice) setCutEditor(true, slice.getAttribute('data-slice-grade'));
});
$('waveform').addEventListener('keydown', function (event) {
  if (event.key !== 'Enter' && event.key !== ' ') return;
  var slice = event.target.closest('[data-slice-grade]');
  if (!slice) return;
  event.preventDefault();
  setCutEditor(true, slice.getAttribute('data-slice-grade'));
});
$('closeCutEditor').addEventListener('click', function () { setCutEditor(false); });
$('cutEditorScrim').addEventListener('click', function () { setCutEditor(false); });
$('cutGradeSelect').addEventListener('click', function (event) {
  var button = event.target.closest('[data-cut-grade]');
  if (button) {
    setCutGrade(button.getAttribute('data-cut-grade'));
    previewCutSelection();
  }
});
$('cutWaveform').addEventListener('click', function (event) {
  var range = event.target.closest('[data-cut-range]');
  if (range) setCutGrade(range.getAttribute('data-cut-range'));
});
$('cutWaveform').addEventListener('pointerdown', function (event) {
  var handle = event.target.closest('[data-cut-handle]');
  if (handle) {
    event.preventDefault();
    var grade = handle.getAttribute('data-cut-grade');
    setCutGrade(grade);
    state.cutEditor.drag = { type: 'handle', grade: grade, edge: handle.getAttribute('data-cut-handle'), startX: event.clientX, startY: event.clientY, moved: false };
    return;
  }
  var range = event.target.closest('[data-cut-range]');
  if (range) {
    event.preventDefault();
    var grade = range.getAttribute('data-cut-range');
    setCutGrade(grade);
    var selected = state.fixed[grade];
    state.cutEditor.drag = { type: 'range', grade: grade, startX: event.clientX, startY: event.clientY, start: selected.slice.start, end: selected.slice.end, moved: false };
    return;
  }
  state.cutEditor.drag = { type: 'pan', startX: event.clientX, startY: event.clientY, center: state.cutEditor.center, moved: false };
});
$('cutViewport').addEventListener('wheel', function (event) {
  event.preventDefault();
  var bounds = $('cutViewport').getBoundingClientRect();
  var view = cutViewRange();
  if (event.shiftKey) {
    state.cutEditor.center = Math.max(0, Math.min(1, state.cutEditor.center + event.deltaY * .0007 / state.cutEditor.zoom));
  } else {
    var pointer = Math.max(0, Math.min(1, (event.clientX - bounds.left) / Math.max(1, bounds.width)));
    var anchor = view.start + pointer * view.width;
    var maxZoom = Math.max(250, Math.min(3000, (state.data && state.data.duration ? state.data.duration * 30 : 1000)));
    state.cutEditor.zoom = Math.max(1, Math.min(maxZoom, state.cutEditor.zoom * Math.exp(-event.deltaY * .0018)));
    var newWidth = 1 / state.cutEditor.zoom;
    state.cutEditor.center = anchor - (pointer - .5) * newWidth;
    state.cutEditor.center = Math.max(newWidth / 2, Math.min(1 - newWidth / 2, state.cutEditor.center));
  }
  renderCutEditor();
}, { passive: false });
$('historyScrim').addEventListener('click', function () { setHistoryPanel(false); });
$('historyList').addEventListener('click', function (event) {
  var slot = event.target.closest('[data-history-slot]');
  if (!slot) return;
  var index = +slot.getAttribute('data-history-slot');
  if (event.target.closest('.history-delete')) {
    deleteHistorySlot(index);
    return;
  }
  if (event.target.closest('.history-recall')) {
    recallHistorySlot(index);
    setHistoryPanel(false);
  }
});
$('fxRackSelector').addEventListener('click', function (event) {
  var button = event.target.closest('[data-rack]');
  if (!button) return;
  state.editingRack = button.getAttribute('data-rack');
  renderFxPanel();
});
$('fxPanel').addEventListener('click', function (event) {
  var choice = event.target.closest('.choice-group [data-value]');
  if (!choice) return;
  var group = choice.closest('.choice-group');
  var param = group.getAttribute('data-param');
  currentFxRack()[param] = +choice.getAttribute('data-value');
  pushFxParameter(state.editingRack, param);
  renderFxPanel();
  persistFxRacks();
});
[
  { id: 'distortToggle', prop: 'distortOn' },
  { id: 'delayToggle', prop: 'delayOn' },
  { id: 'autoPanToggle', prop: 'autoPanOn' },
  { id: 'reverseToggle', prop: 'reverseOn' },
  { id: 'tapeStopToggle', prop: 'tapeStopOn' },
  { id: 'filterToggle', prop: 'filterOn' },
  { id: 'reverbToggle', prop: 'reverbOn' }
].forEach(function (item) {
  var btn = $(item.id);
  if (btn) {
    btn.addEventListener('click', function () {
      currentFxRack()[item.prop] = !currentFxRack()[item.prop];
      pushFxParameter(state.editingRack, item.prop);
      renderFxPanel();
      persistFxRacks();
    });
  }
});

$('delayPingPong').addEventListener('click', function () {
  currentFxRack().delayPingPong = !currentFxRack().delayPingPong;
  pushFxParameter(state.editingRack, 'delayPingPong');
  renderFxPanel();
  persistFxRacks();
});
var delayTimeBtn = $('delayTimeCycle');
if (delayTimeBtn) {
  delayTimeBtn.addEventListener('click', function () {
    var rack = currentFxRack();
    rack.delayTimeV2 = ((Number(rack.delayTimeV2) || 0) + 1) % 9;
    pushFxParameter(state.editingRack, 'delayTimeV2');
    renderFxPanel();
    persistFxRacks();
  });
}

// FX cycle buttons
[
  { id: 'distortTypeV2Cycle', prop: 'distortTypeV2', count: 5 },
  { id: 'autoPanShapeCycle', prop: 'autoPanShape', count: 4 },
  { id: 'autoPanRateCycle', prop: 'autoPanRate', count: 5 },
  { id: 'filterTypeCycle', prop: 'filterType', count: 4 },
  { id: 'filterSlopeCycle', prop: 'filterSlope', count: 2 },
  { id: 'reverbSizeCycle', prop: 'reverbSize', count: 3 }
].forEach(function (item) {
  var btn = $(item.id);
  if (btn) {
    btn.addEventListener('click', function () {
      var rack = currentFxRack();
      rack[item.prop] = ((Number(rack[item.prop]) || 0) + 1) % item.count;
      pushFxParameter(state.editingRack, item.prop);
      renderFxPanel();
      persistFxRacks();
    });
  }
});
// Fluid pointer-driven FLIP drag-and-drop for FX module reordering (works live during playback)
(function initFxReorderDrag() {
  var body = $('fxBody');
  if (!body) return;

  function flipAnimateSibling(el, deltaY) {
    if (!el || Math.abs(deltaY) < 0.5) return;
    el.style.transition = 'none';
    el.style.transform = 'translate3d(0,' + deltaY.toFixed(2) + 'px,0)';
    void el.offsetWidth;
    el.style.transition = 'transform 185ms cubic-bezier(.22, 1, .36, 1)';
    el.style.transform = 'translate3d(0,0,0)';
  }

  function syncDomOrderLive() {
    var order = Array.prototype.map.call(body.querySelectorAll(':scope > .fx-module'), function (el) {
      return el.getAttribute('data-module');
    });
    currentFxRack().fxOrder = normaliseFxOrder(order);
    pushFxOrder(state.editingRack);
  }

  function updateDragTransform() {
    if (!fxReorderDrag) return;
    var d = fxReorderDrag;
    var uiScale = state.windowScale || 1;
    var dy = ((d.lastClientY - d.startClientY) / uiScale) + (body.scrollTop - d.startScrollTop) - d.swapShift;
    d.moduleEl.style.transform = 'translate3d(0,' + dy.toFixed(2) + 'px,0) scale(1.012)';

    var dragRect = d.moduleEl.getBoundingClientRect();
    var dragMidY = dragRect.top + dragRect.height * 0.5;

    // Check upward swap
    var prev = d.moduleEl.previousElementSibling;
    while (prev && prev.classList.contains('fx-module')) {
      var prevRect = prev.getBoundingClientRect();
      if (dragMidY < prevRect.top + prevRect.height * 0.5) {
        var prevBefore = prevRect.top;
        var dragBefore = dragRect.top;
        body.insertBefore(d.moduleEl, prev);
        var prevAfter = prev.getBoundingClientRect().top;
        var dragAfter = d.moduleEl.getBoundingClientRect().top;
        d.swapShift += (dragAfter - dragBefore) / uiScale;
        d.changed = true;
        flipAnimateSibling(prev, (prevBefore - prevAfter) / uiScale);
        syncDomOrderLive();
        dy = ((d.lastClientY - d.startClientY) / uiScale) + (body.scrollTop - d.startScrollTop) - d.swapShift;
        d.moduleEl.style.transform = 'translate3d(0,' + dy.toFixed(2) + 'px,0) scale(1.012)';
        dragRect = d.moduleEl.getBoundingClientRect();
        dragMidY = dragRect.top + dragRect.height * 0.5;
        prev = d.moduleEl.previousElementSibling;
      } else {
        break;
      }
    }

    // Check downward swap
    var next = d.moduleEl.nextElementSibling;
    while (next && next.classList.contains('fx-module')) {
      var nextRect = next.getBoundingClientRect();
      if (dragMidY > nextRect.top + nextRect.height * 0.5) {
        var nextBefore = nextRect.top;
        var dragBeforeD = dragRect.top;
        body.insertBefore(next, d.moduleEl);
        var nextAfter = next.getBoundingClientRect().top;
        var dragAfterD = d.moduleEl.getBoundingClientRect().top;
        d.swapShift += (dragAfterD - dragBeforeD) / uiScale;
        d.changed = true;
        flipAnimateSibling(next, (nextBefore - nextAfter) / uiScale);
        syncDomOrderLive();
        dy = ((d.lastClientY - d.startClientY) / uiScale) + (body.scrollTop - d.startScrollTop) - d.swapShift;
        d.moduleEl.style.transform = 'translate3d(0,' + dy.toFixed(2) + 'px,0) scale(1.012)';
        dragRect = d.moduleEl.getBoundingClientRect();
        dragMidY = dragRect.top + dragRect.height * 0.5;
        next = d.moduleEl.nextElementSibling;
      } else {
        break;
      }
    }
  }

  function autoScrollTick() {
    if (!fxReorderDrag) return;
    var d = fxReorderDrag;
    var rect = body.getBoundingClientRect();
    var edge = 36;
    var delta = 0;
    if (d.lastClientY < rect.top + edge) {
      delta = -Math.max(1.5, ((rect.top + edge - d.lastClientY) / edge) * 7.5);
    } else if (d.lastClientY > rect.bottom - edge) {
      delta = Math.max(1.5, ((d.lastClientY - (rect.bottom - edge)) / edge) * 7.5);
    }
    if (delta !== 0) {
      var prevScroll = body.scrollTop;
      body.scrollTop += delta;
      if (body.scrollTop !== prevScroll) updateDragTransform();
    }
    d.scrollRaf = requestAnimationFrame(autoScrollTick);
  }

  function finishDrag() {
    if (!fxReorderDrag) return;
    var d = fxReorderDrag;
    fxReorderDrag = null;
    if (d.scrollRaf) cancelAnimationFrame(d.scrollRaf);
    body.classList.remove('is-reordering');

    var el = d.moduleEl;
    el.style.transition = 'transform 170ms cubic-bezier(.22, 1, .36, 1), box-shadow 170ms ease';
    el.style.transform = 'translate3d(0,0,0) scale(1)';
    el.style.boxShadow = 'none';
    setTimeout(function () {
      if (fxReorderDrag && fxReorderDrag.moduleEl === el) return;
      el.classList.remove('is-dragging');
      el.style.transition = '';
      el.style.transform = '';
      el.style.boxShadow = '';
      Array.prototype.forEach.call(body.querySelectorAll(':scope > .fx-module'), function (node) {
        if (!node.classList.contains('is-dragging')) {
          node.style.transition = '';
          node.style.transform = '';
        }
      });
    }, 180);

    if (d.changed) persistFxRacks();
  }

  body.addEventListener('pointerdown', function (event) {
    var handle = event.target.closest('.fx-drag-handle');
    if (!handle || event.button !== 0) return;
    var moduleEl = handle.closest('.fx-module');
    if (!moduleEl) return;
    event.preventDefault();
    event.stopPropagation();

    // Clear any lingering settle transitions before starting fresh drag
    Array.prototype.forEach.call(body.querySelectorAll(':scope > .fx-module'), function (node) {
      node.style.transition = '';
      node.style.transform = '';
      node.style.boxShadow = '';
      node.classList.remove('is-dragging');
    });

    if (handle.setPointerCapture) {
      try { handle.setPointerCapture(event.pointerId); } catch (err) {}
    }

    body.classList.add('is-reordering');
    moduleEl.classList.add('is-dragging');
    moduleEl.style.transition = 'none';
    moduleEl.style.transform = 'translate3d(0,0,0) scale(1.012)';

    fxReorderDrag = {
      pointerId: event.pointerId,
      handle: handle,
      moduleEl: moduleEl,
      startClientY: event.clientY,
      lastClientY: event.clientY,
      startScrollTop: body.scrollTop,
      swapShift: 0,
      changed: false,
      scrollRaf: 0
    };
    fxReorderDrag.scrollRaf = requestAnimationFrame(autoScrollTick);
  });

  document.addEventListener('pointermove', function (event) {
    if (!fxReorderDrag || event.pointerId !== fxReorderDrag.pointerId) return;
    fxReorderDrag.lastClientY = event.clientY;
    updateDragTransform();
  });

  document.addEventListener('pointerup', function (event) {
    if (!fxReorderDrag || event.pointerId !== fxReorderDrag.pointerId) return;
    finishDrag();
  });

  document.addEventListener('pointercancel', function (event) {
    if (!fxReorderDrag || event.pointerId !== fxReorderDrag.pointerId) return;
    finishDrag();
  });
})();

Array.prototype.forEach.call(document.querySelectorAll('.knob'), function (knob) {
  knob.addEventListener('pointerdown', function (event) {
    if (event.button !== 0) return;
    event.preventDefault();
    knob.classList.add('is-dragging');
    state.knobDrag = {
      element: knob,
      param: knob.getAttribute('data-param'),
      lastY: event.clientY,
      value: clamp01(currentFxRack()[knob.getAttribute('data-param')])
    };
    if (knob.setPointerCapture) {
      try { knob.setPointerCapture(event.pointerId); } catch (err) {}
    }
  });
  knob.addEventListener('dblclick', function (event) {
    event.preventDefault();
    var param = knob.getAttribute('data-param');
    var defaults = defaultFxRack(state.editingRack);
    if (defaults[param] != null) {
      setKnobValue(param, defaults[param], knob);
      persistFxRacks();
    }
  });
  knob.addEventListener('wheel', function (event) {
    event.preventDefault();
    var step = event.shiftKey ? 0.0005 : 0.0015;
    setKnobValue(knob.getAttribute('data-param'), currentFxRack()[knob.getAttribute('data-param')] - event.deltaY * step, knob);
    persistFxRacks();
  }, { passive: false });
  knob.addEventListener('keydown', function (event) {
    if (event.key !== 'ArrowUp' && event.key !== 'ArrowRight' && event.key !== 'ArrowDown' && event.key !== 'ArrowLeft') return;
    event.preventDefault();
    var direction = event.key === 'ArrowUp' || event.key === 'ArrowRight' ? 1 : -1;
    var step = event.shiftKey ? 0.005 : 0.02;
    setKnobValue(knob.getAttribute('data-param'), currentFxRack()[knob.getAttribute('data-param')] + direction * step, knob);
    persistFxRacks();
  });
});
document.addEventListener('pointermove', function (event) {
  if (state.cutEditor.drag) {
    if (Math.abs(event.clientX - state.cutEditor.drag.startX) > 3 || Math.abs(event.clientY - state.cutEditor.drag.startY) > 3) {
      state.cutEditor.drag.moved = true;
    }
    if (state.cutEditor.drag.type === 'handle')
      editCutBoundary(state.cutEditor.drag.grade, state.cutEditor.drag.edge, event.clientX);
    else if (state.cutEditor.drag.type === 'range')
      moveCutRange(state.cutEditor.drag, event.clientX);
    else {
      var bounds = $('cutViewport').getBoundingClientRect();
      state.cutEditor.center = state.cutEditor.drag.center - (event.clientX - state.cutEditor.drag.startX) / Math.max(1, bounds.width) / state.cutEditor.zoom;
      var half = .5 / state.cutEditor.zoom;
      state.cutEditor.center = Math.max(half, Math.min(1 - half, state.cutEditor.center));
      renderCutEditor();
    }
  }
  if (!state.knobDrag) return;
  var deltaY = state.knobDrag.lastY - event.clientY;
  state.knobDrag.lastY = event.clientY;
  var scale = event.shiftKey ? 360 : 120;
  state.knobDrag.value = clamp01(state.knobDrag.value + deltaY / scale);
  setKnobValue(state.knobDrag.param, state.knobDrag.value, state.knobDrag.element);
});
document.addEventListener('pointerup', function () {
  if (state.cutEditor.drag) {
    var wasDrag = state.cutEditor.drag;
    state.cutEditor.drag = null;
    syncNativeSequencer();
    if (!wasDrag.moved && (wasDrag.type === 'range' || wasDrag.type === 'handle')) {
      previewCutSelection();
    }
  }
  if (!state.knobDrag) return;
  if (state.knobDrag.element) state.knobDrag.element.classList.remove('is-dragging');
  state.knobDrag = null;
  persistFxRacks();
});
Array.prototype.forEach.call(document.querySelectorAll('.main-menu .dormant'), function (button) {
  button.addEventListener('click', function (event) { event.preventDefault(); });
});
fileInput.addEventListener('change', function (event) { if (event.target.files[0]) fallbackFile(event.target.files[0]); });

// ====================================================================
// NATIVE & HTML5 DRAG & DROP FILE HANDLING
// ====================================================================
['dragenter', 'dragover'].forEach(function (eventName) {
  window.addEventListener(eventName, function (event) {
    event.preventDefault();
    event.stopPropagation();
    if (event.dataTransfer) {
      event.dataTransfer.dropEffect = 'copy';
    }
    var targetElem = $('dropTarget') || document.body;
    if (targetElem) targetElem.classList.add('drag-active');
  }, false);
});

['dragleave', 'dragend'].forEach(function (eventName) {
  window.addEventListener(eventName, function (event) {
    event.preventDefault();
    event.stopPropagation();
    var targetElem = $('dropTarget') || document.body;
    if (targetElem) targetElem.classList.remove('drag-active');
  }, false);
});

window.addEventListener('drop', function (event) {
  event.preventDefault();
  event.stopPropagation();
  var targetElem = $('dropTarget') || document.body;
  if (targetElem) targetElem.classList.remove('drag-active');

  var dt = event.dataTransfer;
  if (dt && dt.files && dt.files.length > 0) {
    var file = dt.files[0];
    var fileName = file.name || (file.path ? file.path.split(/[/\\]/).pop() : '');
    if (!isAudioFileName(fileName)) {
      setStatus('Only audio files are supported (.wav, .mp3, .flac, .aiff, .ogg)');
      return;
    }
    if (file.path) {
      emit('sampleDropped', { path: file.path, nodeId: 'sample_' + Date.now() });
    } else {
      fallbackFile(file);
    }
  }
}, false);

$('transportToggle').addEventListener('click', toggleTransport);
$('bpm').addEventListener('change', function () {
  syncNativeSequencer();
  if (state.playing) emit('setSequencerPlaying', { playing: true, bpm: currentBpm() });
});
$('randomPattern').addEventListener('click', randomPattern);
$('randomSlices').addEventListener('click', randomSlices);
$('patternTitle').addEventListener('click', function () {
  if (!state.customPattern) return;
  $('patternSlot').value = state.customSourceSlot;
  $('patternSavePanel').hidden = false;
  $('patternSlot').focus();
  $('patternSlot').select();
});
$('patternTitle').addEventListener('wheel', function (event) {
  event.preventDefault();
  browsePattern(event.deltaY > 0 ? 1 : -1);
}, { passive: false });
$('savePattern').addEventListener('click', saveCustomPattern);
$('closePatternSave').addEventListener('click', function () { $('patternSavePanel').hidden = true; });
$('patternSlot').addEventListener('input', function (event) {
  event.target.value = event.target.value.replace(/\D/g, '').slice(0, 2);
});
$('patternSlot').addEventListener('keydown', function (event) { if (event.key === 'Enter') saveCustomPattern(); });
state.rightClearDrag = false;
state.fxRightClearDrag = false;

function setModBarFromY(stepIndex, clientY, rect) {
  var ratio = clamp01(1 - (clientY - rect.top) / Math.max(1, rect.height));
  if (state.stepMode === 'gain') {
    state.stepMod.gain[stepIndex] = ratio;
  } else if (state.stepMode === 'pitch') {
    var rawPitch = (ratio * 2 - 1) * 12;
    state.stepMod.pitch[stepIndex] = Math.abs(rawPitch) < 1.35 ? 0 : Math.round(rawPitch);
  } else if (state.stepMode === 'pan') {
    var p = ratio * 2 - 1;
    state.stepMod.pan[stepIndex] = Math.abs(p) < 0.14 ? 0 : p;
  }
  updateSingleModBar(stepIndex);
  syncNativeSequencer();
}

function resetModBar(stepIndex) {
  if (state.stepMode === 'gain') state.stepMod.gain[stepIndex] = 0.7;
  else if (state.stepMode === 'pitch') state.stepMod.pitch[stepIndex] = 0;
  else if (state.stepMode === 'pan') state.stepMod.pan[stepIndex] = 0;
  updateSingleModBar(stepIndex);
  syncNativeSequencer();
}

if ($('stepModeToggle')) {
  $('stepModeToggle').addEventListener('click', function () {
    var order = ['steps', 'gain', 'pitch', 'pan'];
    var idx = order.indexOf(state.stepMode);
    state.stepMode = order[(idx + 1) % order.length];
    renderSequencer();
  });
}

$('stepGrid').addEventListener('pointerdown', function (event) {
  var modBar = event.target.closest('.mod-bar');
  if (modBar) {
    event.preventDefault();
    var stepIdx = +modBar.getAttribute('data-step');
    if (event.button === 2) {
      resetModBar(stepIdx);
      return;
    }
    if (event.button === 0) {
      var rect = modBar.getBoundingClientRect();
      modBar.classList.add('is-dragging');
      modBarPhysics.bars[stepIdx].dragging = true;
      state.modBarDrag = { stepIndex: stepIdx, rect: rect, el: modBar };
      setModBarFromY(stepIdx, event.clientY, rect);
    }
    return;
  }
  if (event.button === 2) {
    event.preventDefault();
    state.rightClearDrag = true;
    var cell = event.target.closest('.step-cell');
    if (cell) clearStep(+cell.getAttribute('data-step'));
  }
});
$('stepGrid').addEventListener('dblclick', function (event) {
  var modBar = event.target.closest('.mod-bar');
  if (!modBar) return;
  resetModBar(+modBar.getAttribute('data-step'));
});
window.addEventListener('pointermove', function (event) {
  if (!state.modBarDrag) return;
  setModBarFromY(state.modBarDrag.stepIndex, event.clientY, state.modBarDrag.rect);
});
function endModBarDrag() {
  if (state.modBarDrag) {
    if (state.modBarDrag.el) state.modBarDrag.el.classList.remove('is-dragging');
    modBarPhysics.bars[state.modBarDrag.stepIndex].dragging = false;
  }
  state.modBarDrag = null;
}
window.addEventListener('pointerup', endModBarDrag);
window.addEventListener('pointercancel', endModBarDrag);
$('stepGrid').addEventListener('pointerenter', function (event) {
  if (state.rightClearDrag) {
    var cell = event.target.closest('.step-cell');
    if (cell) clearStep(+cell.getAttribute('data-step'));
  }
}, true);
$('stepGrid').addEventListener('pointermove', function (event) {
  if (state.rightClearDrag) {
    var elem = document.elementFromPoint(event.clientX, event.clientY);
    if (elem) {
      var cell = elem.closest('.step-cell');
      if (cell) clearStep(+cell.getAttribute('data-step'));
    }
  }
});
$('stepGrid').addEventListener('click', function (event) {
  var half = event.target.closest('.step-half');
  if (!half) return;
  var cell = half.closest('.step-cell');
  editStep(+cell.getAttribute('data-step'), +half.getAttribute('data-half'));
});
$('stepGrid').addEventListener('contextmenu', function (event) {
  event.preventDefault();
});
$('stepGrid').addEventListener('wheel', function (event) {
  var modBar = event.target.closest('.mod-bar');
  if (modBar) {
    event.preventDefault();
    var sIdx = +modBar.getAttribute('data-step');
    var dir = event.deltaY < 0 ? 1 : -1;
    if (state.stepMode === 'gain') state.stepMod.gain[sIdx] = clamp01(state.stepMod.gain[sIdx] + dir * 0.05);
    else if (state.stepMode === 'pitch') state.stepMod.pitch[sIdx] = Math.max(-12, Math.min(12, state.stepMod.pitch[sIdx] + dir));
    else if (state.stepMode === 'pan') {
      var nextPan = Math.max(-1, Math.min(1, state.stepMod.pan[sIdx] + dir * 0.05));
      state.stepMod.pan[sIdx] = Math.abs(nextPan) < 0.03 ? 0 : nextPan;
    }
    updateSingleModBar(sIdx);
    syncNativeSequencer();
    return;
  }
  var cell = event.target.closest('.step-cell');
  if (!cell) return;
  event.preventDefault();
  resizeStep(+cell.getAttribute('data-step'), event.deltaY > 0);
}, { passive: false });

$('fxStepGrid').addEventListener('pointerdown', function (event) {
  var modReadout = event.target.closest('.fx-step.mod-readout');
  if (modReadout) {
    if (event.button === 2) {
      event.preventDefault();
      resetModBar(+modReadout.getAttribute('data-step'));
    }
    return;
  }
  if (event.button === 2) {
    event.preventDefault();
    state.fxRightClearDrag = true;
    var cell = event.target.closest('.fx-step');
    if (cell) clearFxStep(+cell.getAttribute('data-step'));
  }
});
$('fxStepGrid').addEventListener('pointerenter', function (event) {
  if (state.fxRightClearDrag && state.stepMode === 'steps') {
    var cell = event.target.closest('.fx-step');
    if (cell) clearFxStep(+cell.getAttribute('data-step'));
  }
}, true);
$('fxStepGrid').addEventListener('pointermove', function (event) {
  if (state.fxRightClearDrag && state.stepMode === 'steps') {
    var elem = document.elementFromPoint(event.clientX, event.clientY);
    if (elem) {
      var cell = elem.closest('.fx-step');
      if (cell) clearFxStep(+cell.getAttribute('data-step'));
    }
  }
});
$('fxStepGrid').addEventListener('click', function (event) {
  var cell = event.target.closest('.fx-step');
  if (!cell) return;
  if (cell.classList.contains('mod-readout')) {
    resetModBar(+cell.getAttribute('data-step'));
    return;
  }
  editFxStep(+cell.getAttribute('data-step'));
});
$('fxStepGrid').addEventListener('contextmenu', function (event) {
  event.preventDefault();
});

document.addEventListener('pointerup', function (event) {
  if (event.button === 2 || state.rightClearDrag || state.fxRightClearDrag) {
    state.rightClearDrag = false;
    state.fxRightClearDrag = false;
  }
});

window.addEventListener('beforeunload', function () {
  if (state.playing && !state.midiOwnsTransport) {
    pause(false);
    emit('setSequencerPlaying', { playing: false, bpm: currentBpm() });
  }
});
window.addEventListener('pagehide', function () {
  if (state.playing && !state.midiOwnsTransport) {
    pause(false);
    emit('setSequencerPlaying', { playing: false, bpm: currentBpm() });
  }
});
$('outputGain').addEventListener('input', function (event) {
  state.outputGainDb = Math.max(-24, Math.min(12, Number(event.target.value) || 0));
  var normalised = (state.outputGainDb + 24) / 36;
  event.target.setAttribute('aria-valuetext', state.outputGainDb.toFixed(1) + ' dB');
  $('outputGainReadout').textContent = Math.abs(state.outputGainDb) < .05 ? '0' : state.outputGainDb.toFixed(1);
  $('peakFill').parentElement.style.setProperty('--gain-position', (((12 - state.outputGainDb) / 36) * 100).toFixed(2) + '%');
  emit('setFxParameter', { id: 'outputGain', value: normalised });
});
$('clipIndicator').addEventListener('click', function () {
  if (!$('clipIndicator').classList.contains('active')) return;
  emit('clearOutputClip', {});
  $('clipIndicator').classList.remove('active');
});
document.addEventListener('click', function (event) {
  if (!$('mainMenu').hidden && !event.target.closest('.header-menu')) setMainMenu(false);
});
var videoRecorderState = {
  recording: false,
  canvas: null,
  ctx: null,
  mediaRecorder: null,
  chunks: [],
  interval: null,
  startTime: 0,
  timerInterval: null,
  f11DownTime: 0
};

var logoImg = new Image();
logoImg.src = 'logo.webp';

function initVideoRecorderCanvas() {
  if (!videoRecorderState.canvas) {
    videoRecorderState.canvas = document.createElement('canvas');
    // 2x Retina Full HD (1296 x 1296)
    videoRecorderState.canvas.width = 1296;
    videoRecorderState.canvas.height = 1296;
    videoRecorderState.ctx = videoRecorderState.canvas.getContext('2d');
  }
}

function drawVectorFrameToContext(ctx, scale) {
  ctx.save();
  ctx.scale(scale, scale);

  var w = 648, h = 648;
  var bg = themeColour('--bg', '#E0E2DB');
  var panel = themeColour('--panel', '#d1d3cc');
  var panel2 = themeColour('--panel-2', '#c2c4bd');
  var control = themeColour('--control', '#aeb0a9');
  var accent = themeColour('--accent', '#a87800');
  var accentStrong = themeColour('--accent-strong', '#c28d00');
  var text = themeColour('--text', '#30280f');
  var muted = themeColour('--muted', '#877338');
  var active = themeColour('--active', '#E6AF2E');
  var onActive = themeColour('--on-active', '#241b00');
  var playheadColor = themeColour('--playhead', '#30280f');

  // Background
  ctx.fillStyle = bg;
  ctx.fillRect(0, 0, w, h);

  // 1. Header Left: Logo + Wordmark + Sample Meta
  if (logoImg.complete && logoImg.naturalWidth > 0) {
    ctx.drawImage(logoImg, 14, 14, 27, 27);
  }
  ctx.font = '600 10px Quicksand, sans-serif';
  ctx.fillStyle = accent;
  ctx.fillText('WHORL', 48, 27);

  var sampleName = (state.data && state.data.name) ? state.data.name : '';
  if (sampleName) {
    ctx.font = '600 7.5px Quicksand, sans-serif';
    ctx.fillStyle = text;
    ctx.fillText(sampleName.toUpperCase(), 48, 38);
    ctx.font = '400 6.5px Quicksand, sans-serif';
    ctx.fillStyle = muted;
    ctx.fillText('24BIT / 48kHz', 48 + ctx.measureText(sampleName.toUpperCase()).width + 8, 38);
  }

  // 2. Header Right: Tools (Menu, FX, Memory)
  ctx.strokeStyle = accent;
  ctx.lineWidth = 1.6;
  ctx.beginPath();
  ctx.moveTo(614, 18); ctx.lineTo(630, 18);
  ctx.moveTo(614, 23); ctx.lineTo(630, 23);
  ctx.moveTo(614, 28); ctx.lineTo(630, 28);
  ctx.stroke();

  ctx.font = '600 11px Quicksand, sans-serif';
  ctx.fillStyle = accent;
  ctx.fillText('FX', 615, 48);

  ctx.lineWidth = 1.4;
  ctx.strokeRect(614, 56, 14, 14);
  ctx.strokeRect(618, 60, 6, 6);

  // 3. Left Master Output Strip
  ctx.fillStyle = control;
  ctx.fillRect(18, 96, 10, 10);

  ctx.fillStyle = panel;
  ctx.fillRect(22, 114, 4, 300);
  var gainPos = parseFloat(getComputedStyle(document.documentElement).getPropertyValue('--gain-position')) || 33.3;
  ctx.fillStyle = accent;
  var fillH = 300 * (1 - gainPos / 100);
  ctx.fillRect(22, 114 + 300 - fillH, 4, fillH);

  ctx.font = '600 7.5px Quicksand, sans-serif';
  ctx.fillStyle = muted;
  ctx.textAlign = 'center';
  var gainVal = $('outputGainReadout') ? $('outputGainReadout').textContent : '0';
  ctx.fillText(gainVal, 24, 430);
  ctx.textAlign = 'left';

  // 4. Center Orbital Waveforms & Actions
  var cx = 324;
  var cy = 252;
  var radius = 115;

  ctx.strokeStyle = muted;
  ctx.lineWidth = 0.75;
  ctx.setLineDash([2, 5]);
  ctx.beginPath();
  ctx.arc(cx, cy, radius, 0, Math.PI * 2);
  ctx.stroke();
  ctx.setLineDash([]);

  // Draw SVG paths from #waveform
  var svgEl = $('waveform');
  if (svgEl) {
    var paths = svgEl.querySelectorAll('path');
    Array.from(paths).forEach(function (path) {
      var d = path.getAttribute('d');
      var fill = path.getAttribute('fill') || path.style.fill;
      var stroke = path.getAttribute('stroke') || path.style.stroke;
      var fillOpacity = parseFloat(path.getAttribute('fill-opacity') || path.style.fillOpacity || 1);
      var isPlayback = path.classList.contains('slice-playback');
      if (d) {
        try {
          var p2d = new Path2D(d);
          ctx.save();
          ctx.translate(119, 47);
          if (fill && fill !== 'none') {
            if (isPlayback) {
              ctx.fillStyle = playheadColor;
              ctx.globalAlpha = 0.95;
            } else if (fill.startsWith('url')) {
              ctx.fillStyle = panel2;
              ctx.globalAlpha = 0.85;
            } else {
              ctx.fillStyle = fill;
              ctx.globalAlpha = fillOpacity;
            }
            ctx.fill(p2d);
          }
          if (stroke && stroke !== 'none') {
            ctx.strokeStyle = stroke;
            ctx.lineWidth = parseFloat(path.getAttribute('stroke-width') || 1.35);
            ctx.globalAlpha = 0.9;
            ctx.stroke(p2d);
          }
          ctx.restore();
        } catch (e) {}
      }
    });
  }

  // Center Buttons
  ctx.strokeStyle = accent;
  ctx.lineWidth = 1.5;
  ctx.beginPath();
  ctx.moveTo(316, 232); ctx.lineTo(332, 232);
  ctx.moveTo(328, 228); ctx.lineTo(332, 232); ctx.lineTo(328, 236);
  ctx.moveTo(316, 240); ctx.lineTo(332, 240);
  ctx.moveTo(328, 236); ctx.lineTo(332, 240); ctx.lineTo(328, 244);
  ctx.stroke();

  ctx.fillStyle = accent;
  ctx.fillRect(315, 256, 7, 7);
  ctx.fillRect(324, 256, 7, 7);
  ctx.fillRect(315, 265, 7, 7);
  ctx.fillRect(324, 265, 7, 7);

  // 5. Transport Bar
  var isPlaying = state.playing || state.hostPlaying;
  ctx.fillStyle = isPlaying ? active : control;
  ctx.fillRect(14, 472, 28, 26);
  ctx.fillStyle = isPlaying ? onActive : text;
  if (isPlaying) {
    ctx.fillRect(23, 479, 3, 12);
    ctx.fillRect(28, 479, 3, 12);
  } else {
    ctx.beginPath();
    ctx.moveTo(24, 478); ctx.lineTo(34, 485); ctx.lineTo(24, 492);
    ctx.fill();
  }

  ctx.fillStyle = panel;
  ctx.fillRect(46, 472, 70, 26);
  ctx.font = '600 8px Quicksand, sans-serif';
  ctx.fillStyle = muted;
  ctx.fillText('BPM', 52, 488);
  ctx.font = '600 9px Quicksand, sans-serif';
  ctx.fillStyle = text;
  ctx.fillText(String(Math.round(currentBpm())), 80, 488);

  ctx.fillStyle = panel;
  ctx.fillRect(120, 472, 88, 26);
  ctx.font = '600 8.5px Quicksand, sans-serif';
  ctx.fillStyle = text;
  ctx.fillText('PATTERN ' + (state.pattern + 1), 130, 488);

  // 6. 16-Step Sequencer Grid
  var gridY = 512;
  var stepW = 34.5, stepH = 38, gap = 4.5;
  var startX = 14;
  var pat = activePattern();
  var currentStep = Number.isFinite(state.lastNativeStep) ? state.lastNativeStep : -1;
  var currentHalf = Number.isFinite(state.lastNativeHalf) ? state.lastNativeHalf : 0;

  for (var i = 0; i < 16; i++) {
    var x = startX + i * (stepW + gap);
    var stepStr = pat.steps[i] || '-';
    var parts = stepParts(stepStr);

    if (parts.length === 1) {
      var isStepActive = (i === currentStep && isPlaying);
      ctx.fillStyle = isStepActive ? active : panel;
      ctx.fillRect(x, gridY, stepW, stepH);

      ctx.font = '600 12px Quicksand, sans-serif';
      ctx.fillStyle = isStepActive ? onActive : (stepStr === '-' ? muted : text);
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.fillText(stepStr, x + stepW / 2, gridY + stepH / 2);
    } else {
      var halfH = (stepH - 1) / 2;
      for (var hIdx = 0; hIdx < 2; hIdx++) {
        var hY = gridY + hIdx * (halfH + 1);
        var isHalfActive = (i === currentStep && currentHalf === hIdx && isPlaying);
        ctx.fillStyle = isHalfActive ? active : panel;
        ctx.fillRect(x, hY, stepW, halfH);

        var sym = parts[hIdx] || '-';
        ctx.font = '600 9px Quicksand, sans-serif';
        ctx.fillStyle = isHalfActive ? onActive : (sym === '-' ? muted : text);
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.fillText(sym, x + stepW / 2, hY + halfH / 2);
      }
      ctx.fillStyle = bg;
      ctx.fillRect(x, gridY + halfH, stepW, 1);
    }

    // 7. FX Step Grid below
    var fxY = 556;
    var fxH = 20;
    var isFxStepActive = (i === currentStep && isPlaying);
    ctx.fillStyle = isFxStepActive ? active : panel;
    ctx.fillRect(x, fxY, stepW, fxH);

    var fxShape = (pat.fx && pat.fx[i]) || '';
    if (fxShape) {
      ctx.fillStyle = isFxStepActive ? onActive : accent;
      if (fxShape === 'circle') {
        ctx.beginPath();
        ctx.arc(x + stepW / 2, fxY + fxH / 2, 3.5, 0, Math.PI * 2);
        ctx.fill();
      } else if (fxShape === 'triangle') {
        ctx.beginPath();
        ctx.moveTo(x + stepW / 2, fxY + fxH / 2 - 4);
        ctx.lineTo(x + stepW / 2 + 4, fxY + fxH / 2 + 4);
        ctx.lineTo(x + stepW / 2 - 4, fxY + fxH / 2 + 4);
        ctx.fill();
      } else if (fxShape === 'square') {
        ctx.fillRect(x + stepW / 2 - 3.5, fxY + fxH / 2 - 3.5, 7, 7);
      }
    }
  }

  // 8. Open Overlays (FX Panel, Cut Editor)
  var fxPanelEl = $('fxPanel');
  if (fxPanelEl && fxPanelEl.classList.contains('open')) {
    ctx.fillStyle = 'rgba(0,0,0,0.5)';
    ctx.fillRect(0, 0, w, h);
    var panelW = w * 0.666;
    ctx.fillStyle = panel;
    ctx.fillRect(w - panelW, 0, panelW, h);
    ctx.font = '600 11px Quicksand, sans-serif';
    ctx.fillStyle = accent;
    ctx.fillText('EFFECTS MATRIX', w - panelW + 16, 24);
  }

  ctx.restore();
}

function drawVideoFrame() {
  var ctx = videoRecorderState.ctx;
  if (!ctx) return;
  drawVectorFrameToContext(ctx, 2);
}

function startVideoRecording() {
  if (videoRecorderState.recording) return;
  initVideoRecorderCanvas();

  var canvas = videoRecorderState.canvas;
  var stream = canvas.captureStream(30);
  var mimeType = 'video/webm;codecs=vp9';
  if (!MediaRecorder.isTypeSupported(mimeType)) mimeType = 'video/webm;codecs=vp8';
  if (!MediaRecorder.isTypeSupported(mimeType)) mimeType = 'video/webm';

  try {
    videoRecorderState.mediaRecorder = new MediaRecorder(stream, {
      mimeType: mimeType,
      videoBitsPerSecond: 16000000 // 16 Mbps crystal clear Full HD
    });
  } catch (err) {
    try {
      videoRecorderState.mediaRecorder = new MediaRecorder(stream);
    } catch (e2) {
      setStatus('Video recording not supported.');
      return;
    }
  }

  videoRecorderState.chunks = [];
  videoRecorderState.mediaRecorder.ondataavailable = function (e) {
    if (e.data && e.data.size > 0) videoRecorderState.chunks.push(e.data);
  };

  videoRecorderState.mediaRecorder.onstop = function () {
    var blob = new Blob(videoRecorderState.chunks, { type: 'video/webm' });
    var reader = new FileReader();
    reader.onloadend = function () {
      if (reader.result) {
        var base64 = String(reader.result).split(',')[1];
        if (base64) {
          var now = new Date();
          var pad = function (n) { return String(n).padStart(2, '0'); };
          var stamp = now.getFullYear() + '-' + pad(now.getMonth() + 1) + '-' + pad(now.getDate()) + '_'
            + pad(now.getHours()) + '-' + pad(now.getMinutes()) + '-' + pad(now.getSeconds());
          emit('saveVideoData', { data: base64, filename: 'WHORL_' + stamp + '.webm' });
        }
      }
    };
    reader.readAsDataURL(blob);
  };

  videoRecorderState.recording = true;
  videoRecorderState.startTime = Date.now();
  videoRecorderState.mediaRecorder.start(100);

  videoRecorderState.interval = setInterval(function () {
    drawVideoFrame();
  }, 1000 / 30);

  var badge = $('videoRecBadge');
  if (badge) badge.classList.add('active');
  var timerEl = $('recTimer');
  if (timerEl) timerEl.textContent = '00:00';
  clearInterval(videoRecorderState.timerInterval);
  videoRecorderState.timerInterval = setInterval(function () {
    if (!videoRecorderState.recording) return;
    var sec = Math.floor((Date.now() - videoRecorderState.startTime) / 1000);
    var m = Math.floor(sec / 60);
    var s = sec % 60;
    if (timerEl) timerEl.textContent = (m < 10 ? '0' + m : m) + ':' + (s < 10 ? '0' + s : s);
  }, 500);

  setStatus('Recording 30fps Full HD WebM video...');
}

function stopVideoRecording() {
  if (!videoRecorderState.recording) return;
  videoRecorderState.recording = false;
  clearInterval(videoRecorderState.interval);
  clearInterval(videoRecorderState.timerInterval);

  var badge = $('videoRecBadge');
  if (badge) badge.classList.remove('active');

  if (videoRecorderState.mediaRecorder && videoRecorderState.mediaRecorder.state !== 'inactive') {
    videoRecorderState.mediaRecorder.stop();
  }
}

document.addEventListener('keydown', function (event) {
  if (event.key === 'F11' || event.keyCode === 122) {
    event.preventDefault();
    if (!videoRecorderState.recording) {
      videoRecorderState.f11DownTime = Date.now();
      startVideoRecording();
    } else if (Date.now() - videoRecorderState.f11DownTime > 350) {
      stopVideoRecording();
    }
    return;
  }
  if (event.key === 'F12' || event.keyCode === 123) {
    event.preventDefault();
    emit('takeScreenshot', {});
    return;
  }
  if ((event.ctrlKey || event.metaKey) && (event.key === 'z' || event.key === 'Z')) {
    if (state.sliceUndo.length > 0) {
      event.preventDefault();
      undoRandomSlices();
    }
    return;
  }
  if (event.key !== 'Escape') return;
  setMainMenu(false);
  setFxPanel(false);
  setSettingsPanel(false);
  setHistoryPanel(false);
  setCutEditor(false);
});

document.addEventListener('keyup', function (event) {
  if (event.key === 'F11' || event.keyCode === 122) {
    event.preventDefault();
    if (videoRecorderState.recording && Date.now() - videoRecorderState.f11DownTime > 400) {
      stopVideoRecording();
    }
  }
});

window.showScreenshotToast = function (filename) {
  var toast = $('screenshotToast');
  if (toast) {
    toast.textContent = 'SCREENSHOT SAVED · ' + (filename || 'PICTURES');
    toast.classList.add('show');
    clearTimeout(state.screenshotTimer);
    state.screenshotTimer = setTimeout(function () {
      toast.classList.remove('show');
    }, 2400);
  }
  setStatus('Screenshot saved to Pictures/' + filename);
};

window.showVideoToast = function (filename) {
  var toast = $('screenshotToast');
  if (toast) {
    toast.textContent = 'VIDEO SAVED · ' + (filename || 'PICTURES');
    toast.classList.add('show');
    clearTimeout(state.screenshotTimer);
    state.screenshotTimer = setTimeout(function () {
      toast.classList.remove('show');
    }, 2800);
  }
  setStatus('Video saved to Pictures/' + filename);
};

window.addEventListener('resize', renderCircular);

restoreSettings();
renderSequencer();
renderHistoryPanel();
renderMemorySaveButton();
emit('frontendReady', { windowScale: state.windowScale });
