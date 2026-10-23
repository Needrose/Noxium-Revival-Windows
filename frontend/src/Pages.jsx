import React from 'react';
import { Toggle } from './Components';

const windowSettings = [
    { id: "pin_to_top", text: "PIN TO TOP" },
    { id: "stream_proof", text: "STREAM-PROOF" }
]

export function Settings() {
    return(
        <div className='flex flex-col gap-2 p-6'>
            <p className='text-sm'>WINDOW SETTINGS</p>
            <div className='flex flex-col gap-2'>
            {windowSettings.map((item) => (
                <Toggle 
                key={item.id} 
                text={item.text}
                onClick={() => console.log(`clicked toggle: ${item.id}`)}
                />
            ))}
            </div>
        </div>
    );
}