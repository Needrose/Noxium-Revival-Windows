import React, { useState } from 'react';
import { Toggle } from './Components';

const windowSettings = [
    { id: "pin_to_top", text: "PIN TO TOP" },
    { id: "stream_proof", text: "STREAM-PROOF" }
];

export function Settings() {
    const [toggles, setToggles] = useState({
        pin_to_top: false,
        stream_proof: true
    });

    const handleToggle = (id) => {
        setToggles((prev) => ({
            ...prev,
            [id]: !prev[id]
        }));
    };

    return (
        <div className='flex flex-col gap-2 p-6'>
            <p className='text-sm'>WINDOW SETTINGS</p>
            <div className='flex flex-col gap-2'>
                {windowSettings.map((item) => (
                    <Toggle 
                        key={item.id} 
                        id={item.id}
                        text={item.text}
                        className={toggles[item.id] ? "tactive" : "tinactive"}
                        onClick={() => handleToggle(item.id)}
                    />
                ))}
            </div>
        </div>
    );
}