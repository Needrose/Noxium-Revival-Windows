import { useEffect, useRef, useState } from "react";
import { useFixedPanel } from "../utils/usePanel";
import { Divider } from "./Divider";

function ExplorerPanel({ registry, leaving }) {
    const panelRef = useRef(null);
    useFixedPanel(registry, "explorer", panelRef);

    return (
        <aside
            ref={panelRef}
            data-solid
            className={`fixed bottom-4 right-4 top-4 flex w-72 max-w-[calc(100vw-2rem)] select-none flex-col overflow-hidden rounded-2xl border-3 border-stroke bg-toolbar shadow-[0_2px_8px_1px_rgba(0,0,0,0.27)] ${
                leaving ? "panel-out pointer-events-none" : "panel-in"
            }`}
        >
            <header className="flex h-10 shrink-0 items-center px-3">
                <span className="min-w-0 truncate font-medium text-text-white">explorer</span>
            </header>
            <Divider className="w-[calc(100%-1.5rem)]" />
        </aside>
    );
}

export function Explorer({ open, ...props }) {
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
    return <ExplorerPanel {...lastProps.current} leaving={!open} />;
}
