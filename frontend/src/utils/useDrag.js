import { useEffect, useLayoutEffect, useRef } from "react";
import { findClearPosition, fixedRects, resolvePanelPosition } from "./panels";

export function useDrag(panelRef, natural) {
  const position = useRef({ x: 0, y: 0 });
  const target = useRef({ x: 0, y: 0 });
  const dragOffset = useRef(null);
  const frame = useRef(null);
  const lastTime = useRef(null);

  const size = () => ({ width: panelRef.current.offsetWidth, height: panelRef.current.offsetHeight });

  const place = (next) => {
    position.current = next;
    const ratio = window.devicePixelRatio;
    panelRef.current.style.translate = `${Math.round(next.x * ratio) / ratio}px ${Math.round(next.y * ratio) / ratio}px`;
  };

  const settle = (next) => {
    target.current = next;
    place(next);
    frame.current = lastTime.current = null;
  };

  const animate = (time) => {
    const elapsed = lastTime.current === null ? 16 : time - lastTime.current;
    lastTime.current = time;
    const blend = 1 - Math.exp(-elapsed / 65);
    const current = position.current;
    const goal = target.current;
    const { width, height } = size();
    const next = resolvePanelPosition(
      current,
      { x: current.x + (goal.x - current.x) * blend, y: current.y + (goal.y - current.y) * blend },
      width,
      height,
      fixedRects(),
    );
    if (Math.hypot(goal.x - next.x, goal.y - next.y) < 0.5) return settle(next);
    if (Math.hypot(current.x - next.x, current.y - next.y) < 0.01) return settle(current);
    place(next);
    frame.current = requestAnimationFrame(animate);
  };

  const fitToSpace = () => {
    const unit = parseFloat(getComputedStyle(document.documentElement).fontSize);
    const rects = fixedRects();
    for (let scale = 1; scale >= 0.4; scale -= 0.05) {
      const width = Math.min(natural.width * unit * scale, window.innerWidth);
      const height = Math.min(natural.height * unit * scale, window.innerHeight);
      const spot = findClearPosition(target.current, width, height, rects);
      if (!spot) continue;
      panelRef.current.style.width = `${width / unit}rem`;
      panelRef.current.style.height = `${height / unit}rem`;
      cancelAnimationFrame(frame.current);
      settle(spot);
      return;
    }
  };

  useLayoutEffect(() => {
    panelRef.current.style.width = `${natural.width}rem`;
    panelRef.current.style.height = `${natural.height}rem`;
    const { width, height } = size();
    settle(
      resolvePanelPosition(
        { x: 0, y: 0 },
        { x: (window.innerWidth - width) / 2, y: (window.innerHeight - height) / 2 },
        width,
        height,
        [],
      ),
    );
    fitToSpace();
    return () => cancelAnimationFrame(frame.current);
  }, []);

  useEffect(() => {
    const moveTo = (event) => {
      if (!dragOffset.current) return;
      const { width, height } = size();
      target.current = resolvePanelPosition(
        target.current,
        { x: event.clientX - dragOffset.current.x, y: event.clientY - dragOffset.current.y },
        width,
        height,
        fixedRects(),
      );
      frame.current ??= requestAnimationFrame(animate);
    };
    const release = (event) => {
      if (!dragOffset.current) return;
      moveTo(event);
      dragOffset.current = null;
    };
    const refit = () => {
      if (dragOffset.current) return;
      fitToSpace();
    };
    window.addEventListener("pointermove", moveTo);
    window.addEventListener("pointerup", release);
    window.addEventListener("resize", refit);
    const observer = new ResizeObserver(refit);
    document.querySelectorAll("[data-fixed]").forEach((element) => observer.observe(element));
    return () => {
      observer.disconnect();
      window.removeEventListener("pointermove", moveTo);
      window.removeEventListener("pointerup", release);
      window.removeEventListener("resize", refit);
    };
  }, []);

  const onPointerDown = (event) => {
    if (event.button !== 0 || event.target.closest("button")) return;
    dragOffset.current = {
      x: event.clientX - position.current.x,
      y: event.clientY - position.current.y,
    };
  };

  return { onPointerDown };
}
