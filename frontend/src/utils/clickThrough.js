import { invoke } from "@tauri-apps/api/core";

export function enableClickThrough(selector = "[data-solid]") {
  let frame = 0;
  let lastKey = "";

  const reportRects = () => {
    const rects = [...document.querySelectorAll(selector)].map((element) => {
      const { left, top, width, height } = element.getBoundingClientRect();
      return [left, top, width, height];
    });
    const key = JSON.stringify(rects);
    if (key !== lastKey) {
      lastKey = key;
      invoke("set_hit_rects", { rects });
    }
    frame = requestAnimationFrame(reportRects);
  };

  reportRects();
  return () => cancelAnimationFrame(frame);
}
