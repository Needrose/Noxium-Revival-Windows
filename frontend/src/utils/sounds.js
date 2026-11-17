const files = import.meta.glob("../assets/sounds/*.{mp3,wav,ogg,m4a}", {
  eager: true,
  query: "?url",
  import: "default",
});
const ctx = new (window.AudioContext || window.webkitAudioContext)();
const bufs = {};

const load = Object.entries(files).map(async ([path, url]) => {
  const res = await fetch(url);
  bufs[path.split("/").pop()] = await ctx.decodeAudioData(await res.arrayBuffer());
});

export const ready = Promise.all(load);

export function playSound(name, vol = 1) {
  const b = bufs[name];
  if (!b) return false;
  if (ctx.state === "suspended") ctx.resume();
  const src = ctx.createBufferSource();
  const g = ctx.createGain();
  src.buffer = b;
  g.gain.value = Math.max(0, Math.min(1, vol));
  src.connect(g).connect(ctx.destination);
  src.start(0);
  return true;
}
