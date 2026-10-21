import React from "react";

export function NavButton({id, text, onClick}) {
  return (
    <button id={id} className="nav-button flex flex-col text-white text-2xl pt-3.5 gap-3.5 transition-colors duration-200" onClick={onClick}>
      <p className="px-3.5 flex flex-row justify-center items-center">{text}</p>
      <div className="underline h-px w-0"></div>
    </button>
  );
}