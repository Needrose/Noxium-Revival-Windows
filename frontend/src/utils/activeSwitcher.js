export function enableActiveSwitchers() {
  const handleClick = (event) => {
    if (!(event.target instanceof Element)) return;

    const switcher = event.target.closest(".noxium-active-switcher");
    if (!switcher) return;

    const activeClasses = switcher.dataset.activeClass?.split(/\s+/).filter(Boolean) ?? [];
    const inactiveClasses = switcher.dataset.inactiveClass?.split(/\s+/).filter(Boolean) ?? [];
    if (!activeClasses.length || !inactiveClasses.length) return;

    const isActive = activeClasses.every((className) => switcher.classList.contains(className));
    for (const className of [...activeClasses, ...inactiveClasses]) {
      switcher.classList.remove(className);
    }
    for (const className of isActive ? inactiveClasses : activeClasses) {
      switcher.classList.add(className);
    }

    const active = !isActive;
    if (switcher.getAttribute("role") === "switch") {
      switcher.setAttribute("aria-checked", String(active));
    }

    switcher.dispatchEvent(new CustomEvent("noxium-active-switcher-change", {
      detail: { active },
    }));
  };

  document.addEventListener("click", handleClick);
  return () => document.removeEventListener("click", handleClick);
}