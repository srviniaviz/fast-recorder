// Faz o papel do programa no navegador: recebe os comandos do painel e devolve
// o estado. Nada é gravado e nenhum arquivo é lido.
(() => {
  const query = new URLSearchParams(location.search);
  const pad = value => String(value).padStart(2, '0');
  const clock = total => (total >= 3600 ? [total / 3600, total % 3600 / 60, total % 60] : [total / 60, total % 60]).map(x => pad(Math.floor(x))).join(':');
  const months = ['jan', 'fev', 'mar', 'abr', 'mai', 'jun', 'jul', 'ago', 'set', 'out', 'nov', 'dez'];
  const recording = (date, seconds, size) => {
    const day = `${date.getFullYear()}-${pad(date.getMonth() + 1)}-${pad(date.getDate())}`;
    const name = `Fast Record ${day} ${pad(date.getHours())}-${pad(date.getMinutes())}-${pad(date.getSeconds())}-120.mp4`;
    return {time: `${date.getDate()} ${months[date.getMonth()]}, ${pad(date.getHours())}:${pad(date.getMinutes())}`, name, path: name, duration: clock(seconds), size};
  };
  const daysAgo = (days, hour, minute) => { const d = new Date(); d.setDate(d.getDate() - days); d.setHours(hour, minute, 25); return d; };
  const segments = [
    'Oi, pessoal. Na aula de hoje a gente vai falar sobre funções.',
    'Até agora, todo o nosso código estava em um bloco só, de cima para baixo.',
    'Isso funciona, mas quando o programa cresce, fica difícil de ler.',
    'Uma função é um pedaço de código com nome, que você pode chamar quando precisar.',
    'Pensa em uma receita: você escreve uma vez e usa quantas vezes quiser.',
    'Vamos abrir o editor e criar a primeira.',
  ].map((text, i) => ({startMs: i * 6000, text}));
  const windows = [['Aula 04 - Funções', 'Google Chrome'], ['main.cpp - Visual Studio Code', 'Visual Studio Code'], ['Notas e frequência.xlsx', 'Microsoft Excel'], ['Reunião semanal', 'Microsoft Teams'], ['Músicas para estudar', 'Spotify']]
    .map(([title, app], i) => ({id: String(i), title, app, icon: '', minimized: i === 4, current: false}));

  const state = {
    recording: false, paused: false, elapsedSeconds: 0, microphone: false, systemAudio: true, pinned: false,
    startWithWindows: true, updateAvailable: false, updateBusy: false, updateStatus: 'Fast Record atualizado',
    engine: 'auto', codec: 'h264', area: 'monitor', resolution: '1920x1080', fps: '60', bitrate: 20,
    capability: 'H.264 por hardware disponível; o Media Foundation escolherá o encoder.', target: null,
    recordings: [recording(daysAgo(1, 10, 40), 767, '1,8 GB'), recording(daysAgo(3, 14, 5), 492, '1,2 GB'), recording(daysAgo(6, 21, 5), 2882, '6,4 GB'), recording(daysAgo(8, 9, 30), 95, '231 MB')],
    transcription: {videoPath: 'v', videoName: 'Aula 04 - Funções.mp4', modelId: 'base', modelReady: true, readyModels: ['base'], busy: false, progress: 0, status: 'Concluída', segments},
  };
  const t = state.transcription;
  const paint = () => {
    window.fastRecord.setState(state);
    if (parent !== window) parent.postMessage({source: 'fast-record-painel', recording: state.recording, paused: state.paused, seconds: Math.floor(state.elapsedSeconds), area: state.area}, '*');
  };
  let last = 0;
  setInterval(() => {
    const now = performance.now();
    if (state.recording && !state.paused) { state.elapsedSeconds += (now - last) / 1000; paint(); }
    last = now;
  }, 250);
  let job = 0;
  const work = (label, done) => {
    clearInterval(job); Object.assign(t, {busy: true, progress: 0, status: label, segments: []});
    job = setInterval(() => { t.progress += 4; if (t.progress >= 100) { clearInterval(job); t.busy = false; done(); } paint(); }, 90);
  };
  const start = target => { Object.assign(state, {recording: true, paused: false, elapsedSeconds: 0, target}); last = performance.now(); };
  const pickWindow = id => { const w = windows.find(x => x.id === id); return {title: w.title, app: w.app, icon: '', closed: false}; };
  const commands = {
    ready: () => {
      const tab = [...document.querySelectorAll('[data-tab]')].find(x => x.dataset.tab === query.get('aba'));
      if (tab) setTimeout(() => tab.click());
    },
    pin: () => { state.pinned = !state.pinned; },
    'toggle-mic': () => { state.microphone = !state.microphone; },
    'toggle-system-audio': () => { state.systemAudio = !state.systemAudio; },
    'toggle-start-with-windows': () => { state.startWithWindows = !state.startWithWindows; },
    record: () => { if (state.area === 'window') window.fastRecord.showWindowPicker(windows, {}); else start(null); },
    'record-window': id => { if (state.recording) state.target = pickWindow(id); else start(pickWindow(id)); },
    'switch-window': () => window.fastRecord.showWindowPicker(windows.map(w => ({...w, current: w.title === state.target?.title})), {switching: true}),
    pause: () => { state.paused = !state.paused; },
    stop: () => {
      const seconds = Math.max(1, Math.floor(state.elapsedSeconds));
      const size = (seconds * state.bitrate / 8).toFixed(1).replace('.', ',') + ' MB';
      state.recordings = [recording(new Date(), seconds, size), ...state.recordings].slice(0, 6);
      Object.assign(state, {recording: false, paused: false, target: null});
    },
    'choose-transcription-video': () => Object.assign(t, {videoPath: 'v', videoName: 'Aula 04 - Funções.mp4', status: 'Vídeo escolhido.', segments: []}),
    'transcription-model': id => { t.modelId = id; t.modelReady = t.readyModels.includes(id); t.status = 'Modelo escolhido.'; },
    'download-whisper-model': () => work('Baixando o modelo…', () => { t.readyModels.push(t.modelId); t.modelReady = true; t.status = 'Modelo pronto.'; }),
    'start-transcription': () => work('Transcrevendo…', () => { t.segments = segments; t.status = 'Concluída'; }),
    'cancel-transcription': () => { clearInterval(job); t.busy = false; t.status = 'Transcrição cancelada.'; },
    'copy-transcript': () => { navigator.clipboard?.writeText(t.segments.map(x => x.text).join('\n')).catch(() => {}); },
  };
  const values = ['area', 'engine', 'codec', 'resolution', 'fps', 'bitrate'];
  const host = {
    postMessage(message) {
      const cut = message.indexOf(':'), name = cut < 0 ? message : message.slice(0, cut), value = message.slice(cut + 1);
      if (values.includes(name)) state[name] = name === 'bitrate' ? Number(value) : value;
      else commands[name]?.(value);
      paint();
    },
  };
  window.chrome = Object.assign(window.chrome || {}, {webview: host});
})();
