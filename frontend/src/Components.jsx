import React from "react";

export function NavButton({id, text, onClick, className}) {
  return (
    <button id={id} className={`nav-button flex flex-col items-center justify-center text-xl pt-3.5 gap-3.5 transition-colors duration-200 ${className}`} onClick={onClick}>
      <p className="px-4 flex flex-row justify-center items-center">{text}</p>
      <div className="underline nox-border h-px w-0" />
    </button>
  );
}

export function Toggle({id, onClick, text, className}) {
  return (
    <div className="flex flex-row items-center gap-4">
      <div className={`h-8 w-8 border-3 border-transparent nox-border cursor-pointer nox-toggle ${className}`} onClick={onClick} id={id}/>
      <p className="text-xl">{text}</p>
    </div>
  );
}