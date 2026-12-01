#![allow(non_upper_case_globals, non_snake_case)]

use std::fs;
use std::io::{BufRead, BufReader, Read, Write};
use std::net::{SocketAddr, TcpStream};
#[cfg(target_os = "macos")]
use std::process::{Child, Command, Stdio};
use std::path::PathBuf;
use std::sync::atomic::{AtomicBool, AtomicI32, AtomicU64, Ordering};
use std::sync::{Mutex, OnceLock};
use std::time::{Duration, Instant};
use tauri::{Emitter, Manager};

mod tray;

static app: OnceLock<tauri::AppHandle> = OnceLock::new();
static start: OnceLock<Instant> = OnceLock::new();
static hitRects: Mutex<Vec<[f64; 4]>> = Mutex::new(Vec::new());
static covers: Mutex<Vec<[f64; 4]>> = Mutex::new(Vec::new());
static origin: Mutex<[f64; 2]> = Mutex::new([0.0, 0.0]);
static overlayActive: AtomicBool = AtomicBool::new(false);
static tapFailed: AtomicBool = AtomicBool::new(false);
static pointerMode: AtomicI32 = AtomicI32::new(0);
static lastMove: AtomicU64 = AtomicU64::new(0);
static watchGeneration: AtomicU64 = AtomicU64::new(0);
#[cfg(target_os = "macos")]
static backend: Mutex<Option<Child>> = Mutex::new(None);

#[cfg(target_os = "macos")]
unsafe extern "C" {
    fn kill(pid: i32, signal: i32) -> i32;
}

#[cfg(target_os = "macos")]
fn backend_path() -> Result<PathBuf, String> {
    let exe = std::env::current_exe().map_err(|error| error.to_string())?;
    let folder = exe.parent().ok_or("app path has no parent folder")?;
    let bundled = folder.join("backend");
    if bundled.is_file() {
        return Ok(bundled);
    }

    for folder in folder.ancestors() {
        let dev = folder.join("backend/build/backend");
        if dev.is_file() {
            return Ok(dev);
        }
    }

    Err("backend executable was not found".into())
}

#[cfg(target_os = "macos")]
fn start_backend() -> Result<(), String> {
    let mut child = backend.lock().map_err(|error| error.to_string())?;
    if child.as_mut().is_some_and(|process| process.try_wait().ok().flatten().is_none()) {
        return Ok(());
    }

    let path = backend_path()?;
    *child = Some(
        Command::new(path)
            .stdin(Stdio::null())
            .stdout(Stdio::null())
            .stderr(Stdio::null())
            .spawn()
            .map_err(|error| error.to_string())?,
    );
    Ok(())
}

#[cfg(target_os = "macos")]
fn stop_backend() {
    let Ok(mut child) = backend.lock() else {
        return;
    };
    let Some(mut process) = child.take() else {
        return;
    };

    unsafe { kill(process.id() as i32, 15) };
    for _ in 0..50 {
        if process.try_wait().ok().flatten().is_some() {
            return;
        }
        std::thread::sleep(Duration::from_millis(100));
    }
    let _ = process.kill();
    let _ = process.wait();
}

fn external_config_path(
    app_handle: &tauri::AppHandle,
) -> Result<PathBuf, Box<dyn std::error::Error>> {
    Ok(app_handle
        .path()
        .document_dir()?
        .join("Noxium")
        .join("External")
        .join("Configs")
        .join("config.jsonc"))
}

#[cfg(target_os = "macos")]
unsafe extern "C" {
    fn rbxContentRect(
        out: *mut f64,
        id: *mut u32,
        covers: *mut f64,
        coverCount: *mut i32,
        needsOrder: *mut bool,
    ) -> bool;
    fn orderAbove(window: *mut std::ffi::c_void, id: u32, occluded: bool);
    fn orderOut(window: *mut std::ffi::c_void);
    fn makeOverlay(window: *mut std::ffi::c_void);
    fn setTextInput(window: *mut std::ffi::c_void, active: bool);
    fn startMouseTap(
        hit: extern "C" fn(f64, f64) -> bool,
        pointer: extern "C" fn(i32, f64, f64, bool, f64, f64),
        failed: extern "C" fn(),
    );
    fn setPointerCursor(cursor: i32);
    fn requestPermissions() -> i32;
}

fn covered(x: f64, y: f64) -> bool {
    covers
        .lock()
        .unwrap()
        .iter()
        .any(|&[rx, ry, rw, rh]| x >= rx && x <= rx + rw && y >= ry && y <= ry + rh)
}

extern "C" fn hitTest(x: f64, y: f64) -> bool {
    if !overlayActive.load(Ordering::Relaxed) || covered(x, y) {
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

extern "C" fn onPointer(kind: i32, x: f64, y: f64, command: bool, deltaX: f64, deltaY: f64) {
    if !overlayActive.load(Ordering::Relaxed) {
        return;
    }
    if kind == 5 {
        if let Some(handle) = app.get() {
            let _ = handle.emit("noxium-left-alt", ());
        }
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
            if kind == 2 {
                if let Some(handle) = app.get() {
                    let _ = handle.emit("noxium-outside-click", ());
                }
            }
            return;
        }
        (-9999.0, -9999.0)
    } else {
        (x - ox, y - oy)
    };
    if let Some(handle) = app.get() {
        let _ = handle.emit("noxium-pointer", (kind, clientX, clientY, command, deltaX, deltaY));
    }
}

extern "C" fn onTapFailed() {
    tapFailed.store(true, Ordering::Relaxed);
    if let Some(handle) = app.get() {
        let _ = handle.emit("noxium-permission-missing", ());
    }
}

#[cfg(target_os = "macos")]
fn followRoblox(window: tauri::WebviewWindow) {
    std::thread::spawn(move || {
        let _ = window.unmaximize();
        let mut last = [0.0f64; 4];
        let mut lastCovers: Vec<[f64; 4]> = Vec::new();
        let mut lastOccluded = false;
        let mut shown = false;
        let mut settle = 0u32;
        let mut idleTicks = 0u32;
        loop {
            let pause = if idleTicks > 120 {
                66
            } else if idleTicks > 30 {
                33
            } else {
                16
            };
            std::thread::sleep(Duration::from_millis(pause));
            let Ok(nsWindow) = window.ns_window() else {
                continue;
            };
            let nsWindow = nsWindow as usize;
            let mut rect = [0.0f64; 4];
            let mut id = 0u32;
            let mut coverCount = 0i32;
            let mut needsOrder = false;
            let mut coverBuf = [0.0f64; 32];
            let found = unsafe {
                rbxContentRect(
                    rect.as_mut_ptr(),
                    &mut id,
                    coverBuf.as_mut_ptr(),
                    &mut coverCount,
                    &mut needsOrder,
                )
            };
            if !found {
                overlayActive.store(false, Ordering::Relaxed);
                idleTicks = 0;
                if shown {
                    shown = false;
                    let _ = window.run_on_main_thread(move || unsafe {
                        orderOut(nsWindow as *mut std::ffi::c_void)
                    });
                }
                continue;
            }

            if tray::overlayHidden.load(Ordering::Relaxed) {
                overlayActive.store(false, Ordering::Relaxed);
                idleTicks = 0;
                if shown {
                    shown = false;
                    let _ = window.run_on_main_thread(move || unsafe {
                        orderOut(nsWindow as *mut std::ffi::c_void)
                    });
                }
                continue;
            }

            let nextCovers: Vec<[f64; 4]> = coverBuf
                .chunks_exact(4)
                .take(coverCount as usize)
                .map(|c| [c[0], c[1], c[2], c[3]])
                .collect();
            let occluded = !nextCovers.is_empty();
            let coversChanged = nextCovers != lastCovers;
            if !shown {
                settle = 120;
            }
            let rectChanged = rect != last || settle > 0;
            settle = settle.saturating_sub(1);

            if coversChanged {
                *covers.lock().unwrap() = nextCovers.clone();
                lastCovers = nextCovers;
            }
            if rectChanged {
                last = rect;
                let [rx, ry, rw, rh] = rect;
                *origin.lock().unwrap() = [rx, ry];
                let _ = window.set_position(tauri::LogicalPosition::new(rx, ry));
                let _ = window.set_size(tauri::LogicalSize::new(rw, rh));
            }
            overlayActive.store(true, Ordering::Relaxed);

            if !shown || needsOrder || occluded != lastOccluded {
                let _ = window.run_on_main_thread(move || unsafe {
                    orderAbove(nsWindow as *mut std::ffi::c_void, id, occluded)
                });
            }
            shown = true;
            lastOccluded = occluded;
            idleTicks = if rectChanged || coversChanged || needsOrder {
                0
            } else {
                idleTicks.saturating_add(1)
            };
        }
    });
}

#[tauri::command]
fn tap_failed() -> bool {
    tapFailed.load(Ordering::Relaxed)
}

#[tauri::command]
fn set_text_input(window: tauri::WebviewWindow, active: bool) {
    #[cfg(target_os = "macos")]
    if let Ok(nsWindow) = window.ns_window() {
        let nsWindow = nsWindow as usize;
        let _ = window.run_on_main_thread(move || unsafe {
            setTextInput(nsWindow as *mut std::ffi::c_void, active)
        });
    }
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
        "not-allowed" => 3,
        _ => 0,
    };
    pointerMode.store(mode, Ordering::Relaxed);
}

fn httpRequest(port: u16, method: &str, path: &str, body: &str) -> Result<(u16, String), String> {
    let address = SocketAddr::from(([127, 0, 0, 1], port));
    let mut stream =
        TcpStream::connect_timeout(&address, Duration::from_millis(300)).map_err(|error| error.to_string())?;
    let _ = stream.set_read_timeout(Some(Duration::from_secs(3)));
    let _ = stream.set_write_timeout(Some(Duration::from_secs(3)));
    let request = format!(
        "{method} /{path} HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\nContent-Type: application/json\r\nContent-Length: {}\r\nConnection: close\r\n\r\n{body}",
        body.len()
    );
    stream.write_all(request.as_bytes()).map_err(|error| error.to_string())?;
    let mut raw = Vec::new();
    stream.read_to_end(&mut raw).map_err(|error| error.to_string())?;
    let text = String::from_utf8_lossy(&raw);
    let (head, content) = text.split_once("\r\n\r\n").ok_or("bad response")?;
    let status = head
        .lines()
        .next()
        .and_then(|line| line.split_whitespace().nth(1))
        .and_then(|code| code.parse::<u16>().ok())
        .ok_or("bad status")?;
    Ok((status, content.to_string()))
}

#[tauri::command]
async fn api_request(port: u16, method: String, path: String, body: Option<String>) -> Result<(u16, String), String> {
    tauri::async_runtime::spawn_blocking(move || httpRequest(port, &method, &path, body.as_deref().unwrap_or("")))
        .await
        .map_err(|error| error.to_string())?
}

fn nextBytes(reader: &mut BufReader<TcpStream>, chunked: bool) -> Option<Vec<u8>> {
    if !chunked {
        let mut buffer = [0u8; 4096];
        return match reader.read(&mut buffer) {
            Ok(0) | Err(_) => None,
            Ok(count) => Some(buffer[..count].to_vec()),
        };
    }
    let mut line = String::new();
    reader.read_line(&mut line).ok()?;
    let size = usize::from_str_radix(line.trim().split(';').next()?, 16).ok()?;
    if size == 0 {
        return None;
    }
    let mut data = vec![0u8; size + 2];
    reader.read_exact(&mut data).ok()?;
    data.truncate(size);
    Some(data)
}

fn streamEvents(handle: &tauri::AppHandle, port: u16, generation: u64) {
    let address = SocketAddr::from(([127, 0, 0, 1], port));
    let Ok(mut stream) = TcpStream::connect_timeout(&address, Duration::from_millis(300)) else {
        return;
    };
    let _ = stream.set_read_timeout(Some(Duration::from_secs(15)));
    let request = format!(
        "GET /events HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\nAccept: text/event-stream\r\nConnection: keep-alive\r\n\r\n"
    );
    if stream.write_all(request.as_bytes()).is_err() {
        return;
    }

    let mut reader = BufReader::new(stream);
    let mut line = String::new();
    if reader.read_line(&mut line).is_err() || !line.contains(" 200") {
        return;
    }
    let mut chunked = false;
    loop {
        line.clear();
        match reader.read_line(&mut line) {
            Ok(0) | Err(_) => return,
            Ok(_) => {}
        }
        let header = line.trim_end().to_ascii_lowercase();
        if header.is_empty() {
            break;
        }
        if header.starts_with("transfer-encoding") && header.contains("chunked") {
            chunked = true;
        }
    }

    let mut pending = String::new();
    while let Some(bytes) = nextBytes(&mut reader, chunked) {
        if watchGeneration.load(Ordering::Relaxed) != generation {
            return;
        }
        pending.push_str(&String::from_utf8_lossy(&bytes));
        while let Some(end) = pending.find("\n\n") {
            let event: String = pending.drain(..end + 2).collect();
            let data = event
                .lines()
                .filter_map(|line| line.strip_prefix("data:"))
                .map(str::trim_start)
                .collect::<Vec<_>>()
                .join("\n");
            if data.is_empty() {
                continue;
            }
            if let Ok(value) = serde_json::from_str::<serde_json::Value>(&data) {
                let _ = handle.emit("noxium-config", value);
            }
        }
    }
}

#[tauri::command]
fn watch_backend(handle: tauri::AppHandle, port: u16) {
    let generation = watchGeneration.fetch_add(1, Ordering::Relaxed) + 1;
    std::thread::spawn(move || {
        streamEvents(&handle, port, generation);
        if watchGeneration.load(Ordering::Relaxed) == generation {
            let _ = handle.emit("noxium-backend-lost", port);
        }
    });
}

#[tauri::command]
fn read_external_config(app_handle: tauri::AppHandle) -> Result<String, String> {
    let path = external_config_path(&app_handle).map_err(|error| error.to_string())?;
    fs::read_to_string(path).map_err(|error| error.to_string())
}

#[tauri::command]
fn external_config_directory(app_handle: tauri::AppHandle) -> Result<String, String> {
    let path = external_config_path(&app_handle).map_err(|error| error.to_string())?;
    let directory = path
        .parent()
        .ok_or_else(|| "config file has no parent directory".to_string())?;
    Ok(directory.to_string_lossy().into_owned())
}

#[tauri::command]
fn request_permissions() -> serde_json::Value {
    #[cfg(target_os = "macos")]
    {
        let status = unsafe { requestPermissions() };
        return serde_json::json!({
            "accessibility": status & 1 != 0,
            "inputMonitoring": status & 2 != 0,
            "eventControl": status & 4 != 0
        });
    }

    #[cfg(not(target_os = "macos"))]
    serde_json::json!({ "supported": false })
}

#[tauri::command]
fn write_external_config(app_handle: tauri::AppHandle, contents: String) -> Result<(), String> {
    let path = external_config_path(&app_handle).map_err(|error| error.to_string())?;
    write_config_file(&path, &contents).map_err(|error| error.to_string())
}

fn write_config_file(path: &std::path::Path, contents: &str) -> std::io::Result<()> {
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent)?;
    }
    let temporary_path = path.with_extension("jsonc.tmp");
    fs::write(&temporary_path, contents)?;
    fs::rename(temporary_path, path)
}

fn strip_jsonc_comments(contents: &str) -> Result<String, String> {
    let mut chars = contents.chars().peekable();
    let mut output = String::with_capacity(contents.len());
    let mut in_string = false;
    let mut escaped = false;

    while let Some(character) = chars.next() {
        if in_string {
            output.push(character);
            if escaped {
                escaped = false;
            } else if character == '\\' {
                escaped = true;
            } else if character == '"' {
                in_string = false;
            }
            continue;
        }

        if character == '"' {
            in_string = true;
            output.push(character);
        } else if character == '/' && chars.peek() == Some(&'/') {
            chars.next();
            for comment_character in chars.by_ref() {
                if comment_character == '\n' {
                    output.push('\n');
                    break;
                }
            }
        } else if character == '/' && chars.peek() == Some(&'*') {
            chars.next();
            let mut closed = false;
            while let Some(comment_character) = chars.next() {
                if comment_character == '*' && chars.peek() == Some(&'/') {
                    chars.next();
                    closed = true;
                    break;
                }
                if comment_character == '\n' {
                    output.push('\n');
                }
            }
            if !closed {
                return Err("unterminated config comment".into());
            }
        } else {
            output.push(character);
        }
    }

    Ok(output)
}

#[tauri::command]
fn update_external_config(
    app_handle: tauri::AppHandle,
    group: String,
    field: String,
    value: serde_json::Value,
) -> Result<(), String> {
    let path = external_config_path(&app_handle).map_err(|error| error.to_string())?;
    let contents = fs::read_to_string(&path).map_err(|error| error.to_string())?;
    let updated = update_config_contents(&contents, &group, &field, value)?;
    write_config_file(&path, &updated).map_err(|error| error.to_string())
}

fn update_config_contents(
    contents: &str,
    group: &str,
    field: &str,
    value: serde_json::Value,
) -> Result<String, String> {
    let json = strip_jsonc_comments(contents)?;
    let mut config: serde_json::Value = serde_json::from_str(&json).map_err(|error| error.to_string())?;
    let section = config
        .get_mut(group)
        .and_then(serde_json::Value::as_object_mut)
        .ok_or_else(|| "unknown config group".to_string())?;
    if !section.contains_key(field) {
        return Err("unknown config field".into());
    }
    section.insert(field.to_string(), value);

    serde_json::to_string_pretty(&config).map_err(|error| error.to_string())
}

fn ensure_external_configs(
    app_handle: &tauri::AppHandle,
) -> Result<(), Box<dyn std::error::Error>> {
    const DEFAULT_CONFIG: &str = include_str!("../../../backend/config.jsonc");

    let config_path = external_config_path(app_handle)?;
    let directory = config_path
        .parent()
        .ok_or("config file has no parent directory")?;

    fs::create_dir_all(&directory)?;

    let default_path = directory.join("defaultConfig.jsonc");

    fs::write(&default_path, DEFAULT_CONFIG)?;
    if !config_path.exists() {
        fs::write(&config_path, DEFAULT_CONFIG)?;
    }

    Ok(())
}

#[cfg_attr(mobile, tauri::mobile_entry_point)]
pub fn run() {
    tauri::Builder::default()
        .plugin(tauri_plugin_opener::init())
        .invoke_handler(tauri::generate_handler![
            set_hit_rects,
            set_pointer,
            set_text_input,
            tap_failed,
            api_request,
            watch_backend,
            read_external_config,
            external_config_directory,
            request_permissions,
            write_external_config,
            update_external_config
        ])
        .setup(|setupApp| {
            ensure_external_configs(setupApp.handle())?;
            #[cfg(target_os = "macos")]
            if let Err(error) = start_backend() {
                eprintln!("backend launch failed: {error}");
            }
            let window = setupApp.get_webview_window("main").unwrap();
            let _ = app.set(setupApp.handle().clone());
            let _ = window.set_ignore_cursor_events(true);
            tray::setup(setupApp)?;
            #[cfg(target_os = "macos")]
            {
                setupApp.set_activation_policy(tauri::ActivationPolicy::Accessory);
                if let Ok(nsWindow) = window.ns_window() {
                    unsafe { makeOverlay(nsWindow) };
                }
                unsafe {
                    requestPermissions();
                    startMouseTap(hitTest, onPointer, onTapFailed);
                }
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
        .build(tauri::generate_context!())
        .expect("error while building tauri application")
        .run(|_, event| {
            #[cfg(target_os = "macos")]
            if matches!(event, tauri::RunEvent::Exit) {
                stop_backend();
            }
        });
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn updates_jsonc_feature_setting() {
        let defaults = include_str!("../../../backend/config.jsonc");
        let updated =
            update_config_contents(defaults, "walkspeed", "enabled", true.into()).unwrap();
        let parsed = serde_json::from_str::<serde_json::Value>(&updated).unwrap();

        assert_eq!(parsed["walkspeed"]["enabled"], true);
    }

    #[test]
    fn writes_config_when_parent_directory_is_missing() {
        let unique = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let directory = std::env::temp_dir().join(format!("noxium-config-test-{unique}"));
        let path = directory.join("Noxium/External/Configs/config.jsonc");

        write_config_file(&path, "first").unwrap();
        assert_eq!(fs::read_to_string(&path).unwrap(), "first");
        write_config_file(&path, "second").unwrap();
        assert_eq!(fs::read_to_string(&path).unwrap(), "second");

        fs::remove_dir_all(directory).unwrap();
    }
}
