# AGENTS.md — bloodprint

`bloodprint` is a personal Bambu Lab X1C (+ AMS) 3D printing control-plane service written in **Blood `0.0.30`**, running as a systemd user service (`bloodprint.service`) on Nexus (`http://127.0.0.1:8420`, Tailscale dashboard `https://nexus.tailad2e26.ts.net:12443/`).

This repository serves two roles:
1. **Print management workspace** — Agents use the `bloodprint` MCP server and CLI here to slice, preview, start, and monitor 3D prints on the X1C.
2. **Service codebase** — Blood workspace for maintaining and extending `bloodprint`.

---

## Managing Prints (MCP + CLI)

### Inspecting the Printer & Jobs
Use the `bloodprint` MCP tools by default:
- `get_status` — live printer state, temperatures, stage, progress, cooldown state, safety flags, camera URLs.
- `get_ams` — loaded AMS filaments, colors, remaining %, active tray.
- `get_camera_snapshot` — live JPEG image from the X1C chamber camera (via `go2rtc`).
- `list_jobs` / `get_job_preview` / `delete_job` — manage sliced jobs and inspect rendered 3D previews and bounding boxes.
- `get_events` — query persisted monotonic printer/safety events (`after_seq`, `limit`).
- `list_sd_files` / `delete_sd_file` — inspect or clean up files on the X1C SD card.
- `mesh_open` / `mesh_run` / `mesh_list_sessions` / `mesh_close` — warm pure-Blood 3D mesh prep & multicolor paint workbench (transparent `.stl`, `.3mf`, `.gcode.3mf` input, atomic batch ops with rollback, X1C bed-fit, crease-bounded flood/plane/region painting, multi-angle contact sheet PNG previews, OrcaSlicer-native multicolor `.3mf` export — **zero Python**).
- `printer_control` — pause, resume, stop, chamber light, speed, temps, AMS load/unload.

### Slicing, Print Craft & Starting Prints (Strict 2-Step Safety Flow)
Read `.agents/skills/x1c-printing/SKILL.md` for full X1C slicing guidance. Core rules for this X1C (`0.4 mm` nozzle, `Textured PEI Plate`, `256×256 mm` bed):
- **Translate creator settings for a CoreXY X1C:** Do **not** blindly apply slow bed-slinger advice (like `8 mm/s` or `0.30 mm` first layer). On Textured PEI, PLA normally runs `first_layer_height = 0.20 mm` at `30–50 mm/s` walls / `50–105 mm/s` infill (`25–35 mm/s` / `50–70 mm/s` for cautious articulated models).
- **Avoid wasting filament & time:** Decorative/articulated models usually need `wall_loops = 2`, `top_shell_layers = 3–4`, and `10–15%` `gyroid` / `adaptivecubic` (or `lightning` for display-only); reserve `3–4` walls and `20–25%` infill for structural parts. Avoid `grid` infill on articulated print-in-place models. Remember uniform scaling multiplies filament by roughly `scale³`.
- **Inspect post-slice `model_info` every time:** `slice_model` and `get_job_preview` return bounding box (`min_x/min_y/size`), `first_layer_time_sec`, `filament_grams`, effective `settings`, automatic X1C `advisories`, and a preview PNG. Check advisories (slow first layer, high material usage, front-left cutter zone `X<18, Y<28`, front LiDAR strip `Y<22`, AMS spool margin) and optimize before presenting to the user.

1. **Slice:** Call `slice_model` with a `.stl`, `.3mf`, `.step`, or pre-sliced `.gcode.3mf` path (supports `layer_height`, `infill_pct`, `wall_loops`, `infill_pattern`, `first_layer_height`, `first_layer_speed`, `first_layer_infill_speed`, `supports`, `brim`, and `process_overrides_json`; defaults to `Textured PEI Plate` / `55°C` for PLA).
2. **Prepare (Step 1):** Call `prepare_print` (`bed_leveling`, `flow_cali`, and `layer_inspect` all default to `true`; specify `ams_slot` to pick a spool). Review the returned thumbnail, estimated time/filament, AMS match, and any safety blockers.
3. **Verify Plate & User Approval:** Never start a physical print without confirming the build plate is clear and having the user's approval. Call `set_plate_clear(clear: true)` only after the user confirms (or after checking the bed on camera when asked).
4. **Start (Step 2):** Call `confirm_start_print` with the single-use `confirm_token` from `prepare_print`. (Large `.gcode.3mf` FTPS uploads are automatically rate-paced at `500 KiB/s` with a size-scaled timeout so X1C telemetry stays live during transfer.)

### Monitoring an Active Print (Event-Driven — No Polling Loops)
**Do NOT write Python or bash `sleep`/polling scripts to wait for print events.**

Instead, use the built-in `bloodprint wait` CLI (available on `PATH` as `bloodprint`, or at `~/.local/bin/bloodprint`). It connects directly to `GET /api/events/stream` over Server-Sent Events (SSE) with zero polling and automatic reconnect:

```bash
bloodprint wait --until print.first_layer_done,print.finished,print.ready_to_remove,print.paused,print.failed,hms.alert --json
```

**Recommended workflow:**
1. Launch `bloodprint wait --until ... --json` as a **single background shell command** and **end your turn** so the runtime wakes you automatically when it exits.
2. When it wakes on a milestone (for example, `print.first_layer_done`, `print.paused`, or `hms.alert`), call `get_status` and `get_camera_snapshot` via MCP, handle or report what happened, and if the print is still running, start another background `bloodprint wait --until ... --after <last_seq> --json`.
3. **If the background command exits with `exit 143` (`SIGTERM`)** without a matching event, that is external shell-runner cleanup — not a printer error. Check `get_status`, `get_events(after_seq=<last_seq>)`, and `get_camera_snapshot` to verify nothing was missed, then restart `bloodprint wait --until ... --after <latest_seq> --json`.

**Available event kinds:**
- `print.started` — print started
- `print.stage_changed` — X1C stage transition (heating, bed leveling, flow calibration, LiDAR scan, etc.)
- `print.prep_complete` — pre-print calibration finished; layer 1 extrusion started
- `print.first_layer_done` — layer 1 finished (good time for a camera inspection)
- `print.progress` — progress percentage / layer update
- `print.paused` — print paused (includes `print_error` details for interactive pauses)
- `print.finished` — print completed (build plate is automatically marked dirty)
- `print.ready_to_remove` — bed cooled to safe removal temperature (`<= 35°C` for PLA)
- `print.failed` — print failed or cancelled
- `hms.alert` — Bambu HMS hardware/firmware alert
- `ams.changed` — AMS tray or active filament changed
- `safety.plate_changed` — build plate clearance updated

Run `bloodprint wait --help` for full options (`--until`, `--after`, `--timeout`, `--json`, `--url`).

---

## Developing `bloodprint`

### Workspace Layout (Blood `0.0.30`)
- `pkg/core/` — shared JSON domain types, HMS / stage / error decoders, AMS matching.
- `pkg/printer/` — AWS-LC TLS 1.2/1.3 C shim (`x1c_tls.c`), MQTT 3.1.1 client, Bambu command encoder, `push_status` state machine, FTPS upload/listing/delete, mock printer loop.
- `pkg/store/` — `bsqlite` SQLite 3 persistence (`data/bloodprint.db`), AES-256-GCM encrypted `PrinterConfig` (`data/master.key`), live event pub/sub.
- `pkg/slicer/` — headless OrcaSlicer `v2.5.5` runner, `.gcode.3mf` inspector, pure-Blood 3D G-code PNG preview renderer, `go2rtc` snapshot client & config sync.
- `pkg/mesh/` — pure-Blood Baku-style warm 3D mesh workbench (STL/3MF loader & exporter with OrcaSlicer `paint_color`, geometry queries, X1C `fit_bed`, multicolor region/flood/plane painting, software Z-buffer contact sheet renderer).
- `pkg/server/` — REST API, SSE `/api/events/stream`, HMAC-SHA256 webhooks, 2-step print workflow, minimal placeholder dashboard HTML.
- `pkg/mcp/` — native Blood MCP server (`/mcp` Streamable HTTP + `mcp-stdio`).
- `app/bloodprint/` — unified daemon + CLI binary (`main.blood`, `daemon.blood`, `cli.blood`, `config.blood`).
- `deploy/` — `docker-compose.yml` (`go2rtc`), `orcaslicer/Dockerfile`.

### Verification & Deploy
```bash
blood check
blood lint
blood test
blood build bloodprint.main -o ./bloodprint
systemctl --user restart bloodprint
```
Restarting `bloodprint.service` is safe mid-print: the X1C prints autonomously from its SD card, and MQTT reconnects in ~1 second.

### Safety & Operational Notes
- Never log, print, or expose the X1C LAN access code (`data/bloodprint.db` stores it encrypted using `data/master.key`).
- Do not modify or overwrite other Tailscale Serve ports on Nexus (`443`, `7443`, `8443`, `9443`, `10443`, `11443` belong to other services; `bloodprint` uses `12443`).
