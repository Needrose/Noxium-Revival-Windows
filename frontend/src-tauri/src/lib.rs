#![allow(non_upper_case_globals, non_snake_case)]

use std::sync::atomic::{AtomicBool, AtomicI32, AtomicU64, Ordering};
use std::sync::{Mutex, OnceLock};
use std::time::{Duration, Instant};
use tauri::{Emitter, Manager};

static app: OnceLock<tauri::AppHandle> = OnceLock::new();
static start: OnceLock<Instant> = OnceLock::new();
static hitRects: Mutex<Vec<[f64; 4]>> = Mutex::new(Vec::new());
static covers: Mutex<Vec<[f64; 4]>> = Mutex::new(Vec::new());
static origin: Mutex<[f64; 2]> = Mutex::new([0.0, 0.0]);
static active: AtomicBool = AtomicBool::new(false);
static pointerMode: AtomicI32 = AtomicI32::new(0);
static lastMove: AtomicU64 = AtomicU64::new(0);

#[cfg(target_os = "macos")]
unsafe extern "C" {
    fn rbxContentRect(out: *mut f64, id: *mut u32, covers: *mut f64, coverCount: *mut i32) -> bool;
    fn orderAbove(window: *mut std::ffi::c_void, id: u32, occluded: bool);
    fn orderOut(window: *mut std::ffi::c_void);
    fn makeOverlay(window: *mut std::ffi::c_void);
    fn startMouseTap(
        hit: extern "C" fn(f64, f64) -> bool,
        pointer: extern "C" fn(i32, f64, f64, bool),
    );
    fn setPointerCursor(cursor: i32);
}

fn covered(x: f64, y: f64) -> bool {
    covers
        .lock()
        .unwrap()
        .iter()
        .any(|&[rx, ry, rw, rh]| x >= rx && x <= rx + rw && y >= ry && y <= ry + rh)
}

extern "C" fn hitTest(x: f64, y: f64) -> bool {
    if !active.load(Ordering::Relaxed) || covered(x, y) {
        return false;
    }
    let [ox, oy] = *origin.lock().unwrap();
    let (clientX, clientY) = (x - ox, y - oy);
    hitRects
        .lock()
        .unwrap()
        .iter()
        .any(|&[rx, ry, rw, rh]| clientX >= rx && clientX <= rx + rw && clientY >= ry && clientY <= ry + rh)
}

extern "C" fn onPointer(kind: i32, x: f64, y: f64, command: bool) {
    if !active.load(Ordering::Relaxed) {
        return;
    }
    if kind == 0 {
        let now = start.get_or_init(Instant::now).elapsed().as_millis() as u64;
        if now.saturating_sub(lastMove.load(Ordering::Relaxed)) < 4 {
            return;
        }
        lastMove.store(now, Ordering::Relaxed);
    }
    let [ox, oy] = *origin.lock().unwrap();
    let (clientX, clientY) = if covered(x, y) {
        if kind != 0 {
            return;
        }
        (-9999.0, -9999.0)
    } else {
        (x - ox, y - oy)
    };
    if let Some(handle) = app.get() {
        let _ = handle.emit("noxium-pointer", (kind, clientX, clientY, command));
    }
}

#[cfg(target_os = "macos")]
fn followRoblox(window: tauri::WebviewWindow) {
    std::thread::spawn(move || {
        let _ = window.unmaximize();
        let mut last = [0.0f64; 4];
        let mut shown = true;
        loop {
            std::thread::sleep(Duration::from_millis(16));
            let Ok(nsWindow) = window.ns_window() else {
                continue;
            };
            let nsWindow = nsWindow as usize;
            let mut rect = [0.0f64; 4];
            let mut id = 0u32;
            let mut occludedCount = 0i32;
            let mut coverBuf = [0.0f64; 32];
            if !unsafe {
                rbxContentRect(rect.as_mut_ptr(), &mut id, coverBuf.as_mut_ptr(), &mut occludedCount)
            } {
                active.store(false, Ordering::Relaxed);
                if shown {
                    shown = false;
                    let _ = window.run_on_main_thread(move || unsafe {
                        orderOut(nsWindow as *mut std::ffi::c_void)
                    });
                }
                continue;
            }
            shown = true;
            let occluded = occludedCount > 0;
            *covers.lock().unwrap() = coverBuf
                .chunks_exact(4)
                .take(occludedCount as usize)
                .map(|c| {
                    let mut arr = [0.0; 4];
                    arr.copy_from_slice(c);
                    arr
                })
                .collect();
            if rect != last {
                last = rect;
                let [rx, ry, rw, rh] = rect;
                *origin.lock().unwrap() = [rx, ry];
                let _ = window.set_position(tauri::LogicalPosition::new(rx, ry));
                let _ = window.set_size(tauri::LogicalSize::new(rw, rh));
            }
            active.store(true, Ordering::Relaxed);
            let _ = window.run_on_main_thread(move || unsafe {
                orderAbove(nsWindow as *mut std::ffi::c_void, id, occluded)
            });
        }
    });
}

#[tauri::command]
fn set_hit_rects(rects: Vec<[f64; 4]>) {
    *hitRects.lock().unwrap() = rects;
}

#[tauri::command]
fn set_pointer(cursor: String) {
    let mode = match cursor.as_str() {
        "pointer" => 1,
        "resize" => 2,
        _ => 0,
    };
    pointerMode.store(mode, Ordering::Relaxed);
}

#[cfg_attr(mobile, tauri::mobile_entry_point)]
pub fn run() {
    tauri::Builder::default()
        .plugin(tauri_plugin_opener::init())
        .invoke_handler(tauri::generate_handler![set_hit_rects, set_pointer])
        .setup(|setupApp| {
            let window = setupApp.get_webview_window("main").unwrap();
            let _ = app.set(setupApp.handle().clone());
            let _ = window.set_ignore_cursor_events(true);
            #[cfg(target_os = "macos")]
            {
                setupApp.set_activation_policy(tauri::ActivationPolicy::Accessory);
                if let Ok(nsWindow) = window.ns_window() {
                    unsafe { makeOverlay(nsWindow) };
                }
                unsafe { startMouseTap(hitTest, onPointer) };
                followRoblox(window.clone());
                std::thread::spawn(|| {
                    let mut was = 0;
                    loop {
                        std::thread::sleep(Duration::from_millis(16));
                        let now = pointerMode.load(Ordering::Relaxed);
                        if now != 0 || now != was {
                            unsafe { setPointerCursor(now) };
                        }
                        was = now;
                    }
                });
            }
            Ok(())
        })
        .run(tauri::generate_context!())
        .expect("error while running tauri application");
}
