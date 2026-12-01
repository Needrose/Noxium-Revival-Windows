import { invoke } from "@tauri-apps/api/core";

export function enableClickThrough(selector = "[data-solid]") {
  const idleLimit = 20;
  let frame = 0;
  let lastKey = "";
  let idleFrames = 0;

  const collectRects = () =>
    [...document.querySelectorAll(selector)]
      .filter((element) => !element.parentElement?.closest(selector) && getComputedStyle(element).pointerEvents !== "none")
      .map((element) => {
        const { left, top, width, height } = element.getBoundingClientRect();
        return [left, top, width, height];
      });

  const tick = () => {
    const rects = collectRects();
    const key = JSON.stringify(rects);
    if (key !== lastKey) {
      lastKey = key;
      idleFrames = 0;
      invoke("set_hit_rects", { rects });
    } else {
      idleFrames += 1;
    }
    frame = idleFrames < idleLimit ? requestAnimationFrame(tick) : 0;
  };

  const wake = () => {
    idleFrames = 0;
    if (!frame) frame = requestAnimationFrame(tick);
  };

  const mutationObserver = new MutationObserver(wake);
  mutationObserver.observe(document.body, {
    childList: true,
    subtree: true,
    attributes: true,
    attributeFilter: ["style", "class", "data-solid"],
  });

  const wakeEvents = ["animationstart", "animationend", "transitionrun", "transitionend"];
  wakeEvents.forEach((name) => document.addEventListener(name, wake, true));
  window.addEventListener("resize", wake);
  document.fonts?.ready.then(wake);
  const intervalId = setInterval(wake, 1000);

  wake();

  return () => {
    cancelAnimationFrame(frame);
    clearInterval(intervalId);
    mutationObserver.disconnect();
    wakeEvents.forEach((name) => document.removeEventListener(name, wake, true));
    window.removeEventListener("resize", wake);
  };
}
