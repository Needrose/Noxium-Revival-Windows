import { useEffect, useLayoutEffect, useRef, useState } from "react";
import { createPortal } from "react-dom";
import { IconRadiusBottomRight, IconX } from "@tabler/icons-react";
import { externalTabs, globalTabs, withoutDividers } from "./utils/tabs";
import { useFixedPanel, usePanel } from "./utils/usePanel";
import "./App.css";

const defaultOptions = ["external", "executor"];

export function Tooltip({ text, top, left, leaving = false }) {
    return createPortal(
        <div
            className={`fixed z-50 -translate-y-1/2 whitespace-nowrap pointer-events-none text-text-white bg-toolbar border-2 border-stroke px-2 py-1 rounded-xl ${
                leaving ? "tooltip-out" : "tooltip-in"
            }`}
            style={{ top, left }}
        >
            {text}
        </div>,
        document.body,
    );
}

export function Switcher({ options = defaultOptions, value, onChange, registry }) {
  const [innerValue, setInnerValue] = useState(options[0]);
  const currentValue = value ?? innerValue;

  const containerRef = useRef(null);
  useFixedPanel(registry, "switcher", containerRef);
  const optionRefs = useRef({});
  const isFirstRender = useRef(true);

  const [pillBox, setPillBox] = useState({ left: 0, top: 0, width: 0, height: 0 });
  const [canAnimate, setCanAnimate] = useState(false);
  const [squishKey, setSquishKey] = useState(0);

  useLayoutEffect(() => {
    const element = optionRefs.current[currentValue];
    const container = containerRef.current;
    if (!element || !container) return;

    const measurePill = () => {
      setPillBox({
        left: element.offsetLeft,
        top: element.offsetTop,
        width: element.offsetWidth,
        height: element.offsetHeight,
      });
    };

    measurePill();
    const rafId = requestAnimationFrame(() => setCanAnimate(true));

    const observer = new ResizeObserver(measurePill);
    observer.observe(container);
    observer.observe(element);
    document.fonts?.ready.then(measurePill);

    return () => {
      cancelAnimationFrame(rafId);
      observer.disconnect();
    };
  }, [currentValue, options]);

  useEffect(() => {
    if (isFirstRender.current) {
      isFirstRender.current = false;
      return;
    }
    setSquishKey((prev) => prev + 1);
  }, [currentValue]);

  const selectOption = (option) => {
    if (value === undefined) setInnerValue(option);
    onChange?.(option);
  };

  return (
    <div
      ref={containerRef}
      data-solid
      className="relative flex flex-wrap sm:flex-nowrap w-fit max-w-full h-fit items-center gap-1.5 sm:gap-2 px-2 py-2.5 sm:px-3 sm:py-2.5 rounded-3xl sm:rounded-full border-2 border-stroke bg-toolbar shadow-[0_8px_24px_rgba(0,0,0,0.45)]"
    >
      <div
        className={`absolute top-0 left-0 pointer-events-none ${
          canAnimate
            ? "transition-[transform,width,height] duration-350 ease-[cubic-bezier(0.22,1,0.36,1)]"
            : ""
        }`}
        style={{
          width: pillBox.width,
          height: pillBox.height,
          transform: `translate(${pillBox.left}px, ${pillBox.top}px)`,
        }}
      >
        <div
          key={squishKey}
          className={`w-full h-full rounded-2xl bg-tb-button ${
            squishKey > 0 ? "animate-switch" : ""
          }`}
        />
      </div>

      {options.map((option) => (
        <button
          key={option}
          ref={(element) => (optionRefs.current[option] = element)}
          type="button"
          onClick={() => selectOption(option)}
          className={`relative z-10 h-7.5 w-fit shrink-0 rounded-2xl px-2 py-0 text-sm whitespace-nowrap transition-colors duration-250 ease-slow sm:px-3 sm:text-base ${
            option === currentValue
              ? "text-text-black"
              : "text-text-white hover:bg-hover cursor-pointer"
          }`}
        >
          {option}
        </button>
      ))}
    </div>
  );
}


function SwapIcon({ icon, replayKey, delay = 25, animateIn = false, isActive = false }) {
    const [state, setState] = useState({ current: icon, key: replayKey, previous: null, swaps: 0, showBg: !isActive });

    if (state.current !== icon || state.key !== replayKey) {
        setState({ current: icon, key: replayKey, previous: state.current, swaps: state.swaps + 1, showBg: !isActive });
    }

    useEffect(() => {
        if (!state.previous) return;
        const timeoutId = setTimeout(
            () => setState((s) => ({ ...s, previous: null })),
            250 + delay
        );
        return () => clearTimeout(timeoutId);
    }, [state.swaps, state.previous, delay]);

    const Current = state.current;
    const Previous = state.previous;
    const style = { animationDelay: `${delay}ms` };
    const animated = state.swaps > 0 || animateIn;

    return (
        <span className="relative block size-5.5">
            {animated && state.showBg && (
                <span
                    key={`bg-${state.swaps}`}
                    className="icon-hover-fade absolute -inset-1 rounded-full bg-hover pointer-events-none"
                    style={{ animationDelay: `${delay}ms, ${delay + 250}ms` }}
                />
            )}
            {Previous && (
                <Previous key={`out-${state.swaps}`} className="icon-out absolute inset-0 size-5.5" style={style} />
            )}
            <Current
                key={`in-${state.swaps}`}
                className={`absolute inset-0 size-5.5 ${animated ? "icon-in" : ""}`}
                style={style}
            />
        </span>
    );
}

const dividerHeight = "0.1rem";

function Divider({ className = "w-[75%]" }) {
    return <div className={`shrink-0 self-center rounded-full bg-divider ${className}`} style={{ height: dividerHeight }} />;
}

export function Sidebar({ tabs = externalTabs, value, onChange, onActiveChange, registry }) {
    const rootRef = useRef(null);
    useFixedPanel(registry, "sidebar", rootRef);

    const staggerms = 40;
    const hasMounted = useRef(false);
    useEffect(() => {
        hasMounted.current = true;
    }, []);

    const selectableTabs = withoutDividers(tabs);
    const selectableGlobalTabs = withoutDividers(globalTabs);
    const layout = [...tabs, { divider: true }, ...globalTabs];
    const modeKey = selectableTabs.map((t) => t.id).join(",");
    const [selectedByMode, setSelectedByMode] = useState({});
    const [activeGlobalId, setActiveGlobalId] = useState(null);
    const rememberedId = selectedByMode[modeKey];
    const modeActiveId = selectableTabs.some((t) => t.id === rememberedId) ? rememberedId : null;
    const activeTab = value !== undefined ? value : activeGlobalId ?? modeActiveId;
    const selectable = [...selectableTabs, ...selectableGlobalTabs];
    const hasActive = selectable.some((t) => t.id === activeTab);
    const lastId = useRef(null);
    if (hasActive) lastId.current = activeTab;
    const shownId = hasActive ? activeTab : lastId.current;
    const shownLayoutIndex = layout.findIndex((item) => !item.divider && item.id === shownId);
    const itemsBefore = layout.slice(0, Math.max(0, shownLayoutIndex));
    const buttonsBefore = itemsBefore.filter((item) => !item.divider).length;
    const dividersBefore = itemsBefore.length - buttonsBefore;
    const inGlobal = selectableGlobalTabs.some((t) => t.id === shownId);
    const prevHasActive = useRef(hasActive);
    const snapPill = hasActive && !prevHasActive.current;
    useEffect(() => {
        prevHasActive.current = hasActive;
    });
    useEffect(() => {
        onActiveChange?.(selectable.find((t) => t.id === activeTab) ?? null);
    }, [activeTab, modeKey]);
    const tabsKey = inGlobal ? "global" : modeKey;

    const [squishKey, setSquishKey] = useState(0);
    const isFirstRender = useRef(true);

    useEffect(() => {
        if (isFirstRender.current) {
            isFirstRender.current = false;
            return;
        }
        setSquishKey((prev) => prev + 1);
    }, [activeTab]);

    const selectTab = (id) => {
        if (id === activeTab) {
            setActiveGlobalId(null);
            setSelectedByMode((prev) => ({ ...prev, [modeKey]: null }));
            onChange?.(null);
            return;
        }
        if (selectableGlobalTabs.some((t) => t.id === id)) {
            setActiveGlobalId(id);
        } else {
            setSelectedByMode((prev) => ({ ...prev, [modeKey]: id }));
            setActiveGlobalId(null);
        }
        onChange?.(id);
    };

    const [tooltips, setTooltips] = useState([]);
    const tooltipCounter = useRef(0);
    const activeTooltip = useRef(null);
    const hideTimer = useRef(null);

    useEffect(() => () => clearTimeout(hideTimer.current), []);

    const dismissTooltip = (key) => {
        setTooltips((prev) => prev.map((t) => (t.key === key ? { ...t, leaving: true } : t)));
        setTimeout(() => setTooltips((prev) => prev.filter((t) => t.key !== key)), 175);
    };

    const showTooltip = (event, tab) => {
        clearTimeout(hideTimer.current);
        if (activeTooltip.current?.tabId === tab.id) return;
        if (activeTooltip.current) dismissTooltip(activeTooltip.current.key);

        const rect = event.currentTarget.getBoundingClientRect();
        const key = ++tooltipCounter.current;
        activeTooltip.current = { tabId: tab.id, key };
        setTooltips((prev) => [
            ...prev,
            { key, text: tab.tooltip, top: rect.top + rect.height / 2, left: rect.right + 12, leaving: false },
        ]);
    };

    const hideTooltip = () => {
        clearTimeout(hideTimer.current);
        hideTimer.current = setTimeout(() => {
            if (activeTooltip.current) dismissTooltip(activeTooltip.current.key);
            activeTooltip.current = null;
        }, 60);
    };

    return (
        <div
            ref={rootRef}
            data-solid
            className="relative flex flex-col w-fit bg-toolbar px-1 py-1.5 rounded-full gap-2 border-2 border-stroke overflow-hidden shadow-[0_8px_24px_rgba(0,0,0,0.45)]"
            style={{
                height: `calc(${selectable.length} * 1.875rem + ${layout.length - selectable.length} * ${dividerHeight} + ${tabs.length + globalTabs.length} * 0.5rem + 0.75rem + 4px)`,
                transition: "height 250ms var(--ease-slow)",
            }}
        >
            <div
                id="nav-active"
                className={`absolute left-1 top-1.5 size-7.5 ${snapPill ? "transition-opacity" : "transition-[transform,opacity]"} duration-350 ease-[cubic-bezier(0.22,1,0.36,1)] pointer-events-none`}
                style={{
                    opacity: hasActive ? 1 : 0,
                    transform: `translateY(calc(${buttonsBefore} * 2.375rem + ${dividersBefore} * (${dividerHeight} + 0.5rem)))`,
                }}
            >
                <div
                    key={tabsKey}
                    className={`size-full ${hasMounted.current ? "container-in" : ""}`}
                >
                    <div
                        key={squishKey}
                        className={`size-full rounded-full bg-tb-button ${squishKey > 0 ? "animate-switch-vertical" : ""}`}
                    />
                </div>
            </div>
            {tabs.map((tab, index) => {
                if (tab.divider) return <Divider key={`divider-${index}`} />;
                const isActive = tab.id === activeTab;

                return (
                    <button
                        key={index}
                        id={tab.id}
                        type="button"
                        onClick={() => selectTab(tab.id)}
                        onMouseEnter={(event) => showTooltip(event, tab)}
                        onMouseLeave={hideTooltip}
                        className={`relative z-10 p-1 rounded-full transition-colors duration-250 ease-slow ${
                            isActive ? "text-text-black" : "text-text-white hover:bg-hover cursor-pointer"
                        }`}
                    >
                        <span
                            key={isActive && squishKey > 0 ? squishKey : "idle"}
                            className={`block ${isActive && squishKey > 0 ? "animate-icon-select" : ""}`}
                        >
                            <SwapIcon icon={tab.icon} delay={selectable.indexOf(tab) * staggerms} animateIn={hasMounted.current} isActive={isActive} />
                        </span>
                    </button>
                );
            })}
            <div className="absolute inset-x-1 bottom-1.5 z-10 flex flex-col gap-2">
                <Divider />
                {globalTabs.map((tab, index) => {
                    if (tab.divider) return <Divider key={`divider-${index}`} />;
                    const isActive = tab.id === activeTab;

                    return (
                        <button
                            key={tab.id}
                            id={tab.id}
                            type="button"
                            onClick={() => selectTab(tab.id)}
                            onMouseEnter={(event) => showTooltip(event, tab)}
                            onMouseLeave={hideTooltip}
                            className={`relative p-1 rounded-full transition-colors duration-250 ease-slow ${
                                isActive ? "text-text-black" : "text-text-white hover:bg-hover cursor-pointer"
                            }`}
                        >
                            <span
                                key={isActive && squishKey > 0 ? squishKey : "idle"}
                                className={`block ${isActive && squishKey > 0 ? "animate-icon-select" : ""}`}
                            >
                                <SwapIcon icon={tab.icon} replayKey={modeKey} delay={selectable.indexOf(tab) * staggerms} isActive={isActive} />
                            </span>
                        </button>
                    );
                })}
            </div>
            {tooltips.map((tip) => (
                <Tooltip key={tip.key} text={tip.text} top={tip.top} left={tip.left} leaving={tip.leaving} />
            ))}
        </div>
    );
}

function SwapTitle({ category, title }) {
    const current = { category, title };
    const [state, setState] = useState({ current, previous: null, swaps: 0 });

    if (state.current.category !== category || state.current.title !== title) {
        setState({ current, previous: state.current, swaps: state.swaps + 1 });
    }

    useEffect(() => {
        if (!state.previous) return;
        const timeoutId = setTimeout(() => setState((s) => ({ ...s, previous: null })), 450);
        return () => clearTimeout(timeoutId);
    }, [state.swaps, state.previous]);

    const textParts = (value, direction, animate) => {
        let wordIndex = 0;
        const renderWords = (text) => String(text ?? "").split(/(\s+)/).map((part, index) => {
            if (!part) return null;
            if (/^\s+$/.test(part)) return part;
            const delay = `${wordIndex++ * 40}ms`;
            return (
                <span
                    key={`${index}-${part}`}
                    className={`inline-block leading-none ${animate ? `tab-title-${direction}` : ""}`}
                    style={{ animationDelay: delay }}
                >
                    {part}
                </span>
            );
        });
        const dividerDelay = `${wordIndex * 40}ms`;
        wordIndex += 1;

        return (
            <>
                {renderWords(value.category)}{" "}
            <span
                className={`inline-block leading-none text-divider ${animate ? `tab-divider-${direction}` : ""}`}
                    style={{ animationDelay: dividerDelay }}
                >
                    |
                </span>
                {" "}{renderWords(value.title)}
            </>
        );
    };

    return (
        <span className="relative block min-w-0 whitespace-nowrap leading-none">
            {state.previous && (
                <span key={`out-${state.swaps}`} className="absolute inset-0 whitespace-nowrap leading-none">
                    {textParts(state.previous, "out", true)}
                </span>
            )}
            <span key={`in-${state.swaps}`} className="relative whitespace-nowrap leading-none">
                {textParts(state.current, "in", state.swaps > 0)}
            </span>
        </span>
    );
}

function TabPanel({ registry, onClose, category, title, leaving }) {
    const { panel, dragProps, resizeProps } = usePanel("tab", registry, onClose);

    return (
        <section
            ref={panel}
            data-solid
            className={`fixed left-0 top-0 flex h-80 w-lg select-none flex-col overflow-hidden rounded-2xl border-3 border-stroke bg-toolbar ${
                leaving ? "panel-out pointer-events-none" : "panel-in"
            }`}
        >
            <header data-solid {...dragProps} className="flex h-10 shrink-0 items-center px-2">
                <div className="flex min-w-0 flex-1 items-center gap-1 px-1 font-medium text-text-white">
                    <SwapTitle category={category} title={title} />
                </div>
                <button
                    type="button"
                    aria-label="Close"
                    onClick={onClose}
                    className="rounded-md p-0.5 cursor-pointer text-text-white/60 transition-colors border-2 border-transparent hover:border-hover"
                >
                    <IconX className="size-5.5" />
                </button>
            </header>
            <Divider className="w-[calc(95%+5.7px)]" />
            <button
                type="button"
                aria-label="Resize tab"
                data-solid
                {...resizeProps}
                className="tab-resizer absolute bottom-1 right-1 z-10 grid size-7 cursor-nwse-resize place-items-center rounded-md text-text-white/50 hover:text-text-white"
            >
                <IconRadiusBottomRight className="size-5.5" />
            </button>
        </section>
    );
}

export function Tab({ open, ...props }) {
    const [mounted, setMounted] = useState(open);
    const lastProps = useRef(props);
    if (open) lastProps.current = props;

    useEffect(() => {
        if (open) {
            setMounted(true);
            return;
        }
        const timeoutId = setTimeout(() => setMounted(false), 275);
        return () => clearTimeout(timeoutId);
    }, [open]);

    if (!open && !mounted) return null;
    return <TabPanel {...lastProps.current} leaving={!open} />;
}
