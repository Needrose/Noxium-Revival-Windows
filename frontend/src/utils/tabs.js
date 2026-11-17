import { IconUser, IconServer, IconEye, IconCrosshair, IconCode, IconScript, IconBooks, IconSettings, IconSearch, IconWorldMap } from "@tabler/icons-react";

const divider = true;

export const withoutDividers = (tabs) => tabs.filter((tab) => !tab.divider);

export const externalTabs = [
    { id: "nav-player", icon: IconUser, tooltip: "player" },
    { id: "nav-server", icon: IconServer, tooltip: "server" },
    { id: "nav-visual", icon: IconEye, tooltip: "visual" },
    { id: "nav-combat", icon: IconCrosshair, tooltip: "combat" },
];

export const executorTabs = [
    { id: "nav-editor", icon: IconCode, tooltip: "editor" },
    { id: "nav-library", icon: IconBooks, tooltip: "script library" },
    { id: "nav-scripts", icon: IconScript, tooltip: "scripts" },
];

export const globalTabs = [
    { id: "nav-search", icon: IconSearch, tooltip: "search" },
    { id: "nav-explorer", icon: IconWorldMap, tooltip: "explorer" },
    { divider },
    { id: "nav-settings", icon: IconSettings, tooltip: "settings" },
];