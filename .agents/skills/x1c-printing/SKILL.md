---
name: x1c-printing
description: Practical slicing, bed layout, material efficiency, and print-craft guide for Cody's Bambu Lab X1C (+ AMS + Textured PEI Plate) managed via Bloodprint. Use whenever choosing slice settings, scaling models, reviewing sliced jobs, or preparing a print on the X1C.
---

# Bambu Lab X1C Print Craft & Slicing Guide

This printer is a **Bambu Lab X1 Carbon (0.4 mm hardened nozzle, 256×256×256 mm build volume, Textured PEI Plate, Micro LiDAR, AI camera, 4-slot AMS)** running in LAN + Developer mode via `bloodprint`.

Do **not** blindly copy generic Ender-3 / bed-slinger creator notes ("print layer 1 at 8 mm/s and 0.30 mm height, 3+ walls, 20%+ infill") onto a CoreXY X1C. Translate creator advice into X1C-appropriate settings and always inspect the post-slice `model_info` before presenting a slice to the user.

---

## 1. X1C Baseline Settings (0.4 mm Nozzle, Textured PEI Plate)

### PLA (Default Material — Bambu PLA Basic / Matte)
- **Bed / Nozzle:** `55°C` Textured PEI Plate, `220°C` nozzle (handled automatically by `Bambu PLA Basic @BBL X1C` + `curr_bed_type: "Textured PEI Plate"`).
- **Layer height:** `0.20 mm Standard @BBL X1C` for most prints; `0.16 mm Optimal @BBL X1C` for finer organic detail or tight print-in-place hinges; `0.24 mm Draft` for quick functional drafts.
- **First layer (critical!):**
  - **Height:** Keep `initial_layer_print_height = 0.20 mm`. Going to `0.30 mm` increases elephant's foot and can fuse tight articulated joints.
  - **Speed:** X1C defaults on Textured PEI are `initial_layer_speed = 50 mm/s` (walls) and `initial_layer_infill_speed = 105 mm/s` (infill).
  - For **delicate small-footprint / print-in-place articulated models** (e.g., flexi dragons with 60+ tiny contact patches), a slightly cautious first layer is `initial_layer_speed = 25–35 mm/s` and `initial_layer_infill_speed = 50–70 mm/s`.
  - **Never** drop first-layer speed to `8–10 mm/s` unless specifically troubleshooting adhesion failures — on a big coiled model that turns layer 1 into a 45–60 minute crawl for zero adhesion benefit on clean Textured PEI.
  - **Target first-layer time:** Normally **2–10 minutes**. If `model_info.first_layer_time_sec` is **> 15 minutes**, stop and re-check `initial_layer_speed` and `initial_layer_infill_speed`.

---

## 2. Material & Time Efficiency (Avoid Over-Building Prints)

Always consider what the print is *for* before accepting default or creator wall/infill counts:

| Print Type | `wall_loops` | `top_shell_layers` / `bottom` | `infill_pct` & `infill_pattern` | Notes |
|---|---|---|---|---|
| **Decorative / display figurine** | `2` | `3–4` / `3` | `5–10%` `lightning` or `10%` `gyroid` | Huge filament & time savings; lightning supports top surfaces with minimal interior plastic. |
| **Articulated / print-in-place toy** (dragons, flexis) | `2` | `4` / `3` | `10–12%` `gyroid` or `adaptivecubic` | **2 walls** is strong enough for PLA links and saves 25–40% filament vs. 3 walls on multi-segment models! Avoid `grid` infill (nozzle crosses intersections and can knock small loose segments off the bed). |
| **Everyday organizer / light functional** | `2–3` | `4` / `3` | `15%` `gyroid` | Good balance of stiffness and print time. |
| **Structural / load-bearing part** | `3–4` | `5` / `4` | `20–25%` `gyroid` or `cubic` | Strength comes mostly from extra walls, not cranking infill past 25%. |

### Scaling Math Watch-Out
- Scaling a model up uniformly by factor `s` scales filament weight by roughly **`s³`** (and surface/wall material by **`s²`** to **`s³`**).
  - Example: scaling a model to `157%` increases volume by **3.87×**!
- Always check `get_ams` before slicing a large print:
  - Bambu RFID spools report `remain_pct` of a 1000 g spool (e.g., `39%` ≈ `390 g` remaining — treat as approximate with a **15–20% safety buffer**).
  - If a slice uses **> 150 g** or **> 8 hours**, check whether reducing `wall_loops` (3 → 2), `top_shell_layers` (5 → 4), or `infill_pattern` (`gyroid` → `adaptivecubic` / `lightning`) cuts material/time meaningfully, and present the trade-off to the user before printing.

---

## 3. Print-in-Place & Articulated Models

- **Never use `grid` or `rectilinear` infill** on multi-segment articulated prints — crossing infill lines click against the nozzle and can dislodge small segments. Prefer `gyroid` or `adaptivecubic`.
- **Keep `first_layer_height = 0.20 mm`** so clearances between hinges stay crisp and don't fuse from over-squish.
- **Avoid brim unless truly needed** (`brim: false` by default on clean Textured PEI) because removing brim from 50+ tiny articulated links is tedious. If small tips lift, prefer slowing first-layer walls to `25–30 mm/s` or using targeted mouse-ears instead of a full brim.
- **Check joint clearances when scaling DOWN** (< 85%): shrinking a print-in-place model shrinks hinge gaps and can fuse joints. Scaling UP generally makes clearances looser (safe).

---

## 4. X1C Bed Layout & Exclusion Zones (256 × 256 mm)

- **Front-left filament cutter exclusion zone:** Keep models clear of **`X < 18 mm, Y < 28 mm`**.
- **Front calibration / flow / LiDAR purge strip:** Keep models clear of **`Y < 22 mm`** when possible (especially when `flow_cali` and `layer_inspect` are enabled, which they are by default).
- **Camera blind spot:** The X1C chamber camera cannot see the very front strip of the plate clearly; keeping prints slightly centered/rearward improves remote first-layer inspection.
- **Plate type:** Always slice with `plate_type: "Textured PEI Plate"` unless the user explicitly swapped plates — slicing for Cool Plate (`35°C`) causes an X1C plate localization pause (`0300_400C`) and poor PLA adhesion.

---

## 5. Mandatory Post-Slice Review Checklist (Before Asking User to Print)

`slice_model` and `get_job_preview` both return `model_info` (including `first_layer_time_sec`, `filament_grams`, `filament_meters`, `min_x_mm`/`max_x_mm`/`min_y_mm`/`max_y_mm`, effective `settings`, and `advisories`) plus a rendered preview image.

Before showing a slice to the user or calling `prepare_print`, ALWAYS review:
1. **`model_info.advisories`:** Resolve or explicitly explain every advisory (slow first layer, thick first layer, high filament usage, long print, exclusion zone proximity, plate mismatch).
2. **`first_layer_time_sec` & `settings.first_layer_speed_mms`:** Verify layer 1 isn't unnecessarily sluggish.
3. **`filament_grams` vs. AMS remaining (`get_ams`):** Confirm the chosen spool has comfortable margin (at least ~15–20% headroom).
4. **Wall/infill efficiency:** Verify `wall_loops`, `top_shell_layers`, `infill_density`, and `infill_pattern` fit the part's purpose (decorative vs. articulated vs. structural).
5. **Visual preview:** Confirm orientation, scale, supports (`supports_used`), and fit look right.
6. **2-step safety flow:** Run `prepare_print` (keeping `bed_leveling`, `flow_cali`, and `layer_inspect` enabled by default), confirm the build plate is physically clear (`set_plate_clear`), get user approval, then `confirm_start_print`.

---

## 6. Warm Mesh Prep & Multicolor Painting (Zero Python)

Never write Python scripts to scale, rotate, bed-fit, inspect, or color-paint a 3D model. Use `bloodprint`'s built-in pure-Blood warm mesh workbench via MCP:

1. **Open any `.stl`, `.3mf`, or `.gcode.3mf`:**
   Call `mesh_open(session: "dragon", input_path: "...", preview: true)`.
   - Accepts `.stl` (binary/ASCII) and `.3mf`/`.gcode.3mf` transparently.
   - Automatically uses live AMS tray colors if `filament_colors` is omitted (or pass explicit `#RRGGBB` colors for Extruders `1..N`, e.g., `["#482960", "#FFFFFF"]`).
2. **Inspect, fit, paint, and verify in single-round atomic batches (`mesh_run`):**
   - **Geometry & bed fit:** `inspect`, `query_components`, `query_peaks` (finds prominent high-Z features like horns/ears/spikes with exact `seed` XYZ coordinates), `pick_points` (exact 3D surface raycast from normalized `(u, v)` coordinates of any camera view — pair with `show_grid: true` on `contact_sheet` views to read off eyes, teeth, claws, or trim coordinates with zero guesswork!), `section_z`, `lay_flat`, `center_on_bed`, `scale`, `rotate`, `fit_bed` (automatically sweeps Z rotations and clears X1C cutter `X<18, Y<28` & LiDAR `Y<22` zones), `filter_components`.
   - **Multicolor painting (Automatic Region Proposals + Smart Fill):**
     1. **Automatic watershed proposals (`segment_region` -> `paint_segments`) — BEST for multi-feature regions (teeth, eyes, Benchy cabin/portholes/smokestack, CAD logos/letters):** Call `segment_region` with `mode: "organic"` (concave-valley watershed for sculpted models) or `mode: "cad"` (sharp-crease facet segmentation for mechanical/architectural parts) over an optional ROI (`min`/`max` box, `center`/`radius`, or `component_ids`), followed by `contact_sheet(shading: "segments")`. Every proposed feature is color-coded with its exact integer ID printed directly on its visible screen centroid, and watershed boundaries snap dead-center into concave creases with zero unpainted fringe. Then paint all chosen IDs in one op via `paint_segments(segment_ids: [...], extruder: N)`.
     2. **Click-to-fill (`paint_smart_fill`):** Concavity-aware smart fill (crosses convex tips/domes freely up to `convex_deg=55°`, stops at concave grooves + flat `Z=0` bed bottoms, snaps seams into valley troughs, auto-fills `<40`-tri speckles, and accepts `view` + `points: [{u, v}]` directly).
     3. **Primitives & refinement:** `paint_clear`, `paint_component`, `paint_box`, `paint_sphere`, `paint_cylinder`, `paint_z_range`, `paint_plane` (all support optional `component_ids` filter), `paint_flood`, `paint_dilate`, `paint_erode`, `paint_smooth`, `subdivide_boundary`.
   - **Safety & iteration:** `snapshot_save` / `snapshot_restore` named checkpoints inside a warm session, or `dry_run: true` to test + preview without committing. Any failed op atomically rolls back the batch.
   - **Visual verification (`contact_sheet`):** Renders a multi-angle PNG (`top_bed` with X1C 256×256 grid + red cutter + amber LiDAR overlays, `iso`, `front`, `right`, or custom close-up views with `target`, `radius_mm`, `azimuth_deg`, `elevation_deg`, `show_grid: true`) in `filament`, `regions`, `segments` (with numbered ID badges), `overhang`, or `valleys` shading and attaches the PNG directly to the MCP tool result. Always render a close-up of painted regions before slicing!
   - **Export & slice:** `export_3mf` writes an OrcaSlicer-native multicolor `.3mf` (`paint_color` attributes + filament metadata). Pass the exported path to `slice_model` with matching `filament_profiles: ["Bambu PLA Basic @BBL X1C", ...]` (one per extruder), then check `model_info.filament_changes`, `flush_waste_grams`, `prime_tower_grams`, `waste_pct`, and `total_estimated_cost`.
3. **Free memory when done:** Call `mesh_close(session: "dragon")`.

---

## 7. Monitoring Notes

- Use `bloodprint wait --until print.first_layer_done,print.finished,print.ready_to_remove,print.paused,print.failed,hms.alert --json` as a single background shell command (SSE-backed, zero polling).
- Routine vision code `0C00_0300_0003_000B` is a normal Micro LiDAR first-layer inspection notice, not a print failure — verify `print_error == 0` and camera snapshot, then continue monitoring.
- Large `.gcode.3mf` uploads (20–100+ MiB) are rate-limited to `500 KiB/s` in `bloodprint` so X1C telemetry stays live during transfer; expect ~1–2 minutes for a ~50 MiB file before MQTT switches to `PREPARE`.
