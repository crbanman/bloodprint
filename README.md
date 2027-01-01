<img src="assets/icon.svg" width="64" height="64" alt="bloodprint logo">

# bloodprint

A self-hosted control plane for a **Bambu Lab X1C + AMS** (LAN Only + Developer Mode), written in **Blood `0.0.30`**.

Monitor and control prints from any device over Tailscale, inspect 3D models and sliced layers in your browser, and let AI agents prep, paint, slice, and watch prints safely through native MCP tools.

> Personal project built for my own Bambu Lab X1C + AMS setup — not meant for wider distribution, so your mileage may vary.

<p align="center">
  <img src="docs/media/dashboard-printing.png" alt="bloodprint active print dashboard" width="100%">
</p>

## What It Does

- **Monitor & control from anywhere:** Live progress, temps, AMS spools, camera snapshots/WebRTC, bed cooldown ETA, and SD card management over Tailscale.
- **Inspect before you print:** Built-in 3D viewer for painted multicolor models, overhangs, and layer-by-layer sliced toolpaths (walls, infill, supports, brim, and prime tower).
- **Prep & colorize models (no Python):** Open `.stl` or `.3mf` files, fit them to the X1C bed, and paint multicolor regions with smart fill or automatic feature segmentation.
- **Slice & estimate:** Headless OrcaSlicer `v2.5.5` with per-filament weight, purge/prime-tower waste, material + electricity cost, and X1C safety advisories.
- **Built for AI agents:** 21 native MCP tools (`/mcp` or stdio), a 2-step print approval flow (`prepare` → `start`) with build-plate clearance checks, and event-driven `bloodprint wait` (SSE, no polling).

## 3D Model & Layer Inspector

Orbit painted multicolor models (including underneath the transparent build plate), check overhangs, and scrub through every sliced layer with feature filters:

<p align="center">
  <img src="docs/media/inspector-demo.gif" alt="Interactive 3D model, under-plate view, overhangs, and layer scrubber walkthrough" width="100%">
</p>

Works on both desktop and mobile alongside X1C print-readiness advisories, cost/waste metrics, and per-extruder AMS slot mapping:

<table>
  <tr>
    <td width="72%">
      <img src="docs/media/inspector-dragon-layers.png" alt="Desktop sliced layers inspector with X1C advisories" width="100%">
    </td>
    <td width="28%">
      <img src="docs/media/mobile-inspector.png" alt="Mobile sliced layers inspector" width="100%">
    </td>
  </tr>
</table>

## Quick Start

Requires **Blood `0.0.30`**.

```sh
# 1. Build
blood build bloodprint.main -o ./bloodprint

# 2. Try locally with the built-in simulated X1C
./bloodprint serve --mock

# 3. Connect your real X1C (credentials are encrypted locally at rest)
./bloodprint setup --host <X1C_IP> --serial <SERIAL> --code <LAN_ACCESS_CODE> --test

# 4. Run the daemon (Dashboard: /, REST + SSE: /api/*, MCP: /mcp)
./bloodprint serve
```

To wait for print milestones in scripts or agent sessions without polling:

```sh
bloodprint wait --until print.first_layer_done,print.finished,print.ready_to_remove,print.paused,print.failed,hms.alert --json
```

See [deploy/README.md](deploy/README.md) to set up `go2rtc` (live camera), headless OrcaSlicer (Docker), and Tailscale HTTPS (`tailscale serve --bg --https=12443 http://127.0.0.1:8420`).

## Project Layout

| Path | Role |
|---|---|
| `app/bloodprint` | Unified daemon + CLI binary |
| `pkg/printer` | X1C LAN MQTT/TLS client, state & cooldown tracking, FTPS upload, mock mode |
| `pkg/slicer` | Headless OrcaSlicer runner, `.gcode.3mf` metrics/advisories, toolpath & camera bridge |
| `pkg/mesh` | Warm 3D mesh workbench (STL/3MF I/O, bed-fit, smart fill, watershed painting, previews) |
| `pkg/server` | REST API, SSE stream, webhooks, 2-step start workflow, embedded dashboard & WebGL2 viewer |
| `pkg/mcp` | Native MCP server (21 tools, 4 resources) over Streamable HTTP and stdio |
| `pkg/store` | SQLite persistence (`bsqlite`), encrypted credentials, and live event bus |
| `pkg/core` | Shared types, HMS/stage decoders, cost estimation, and AMS slot matching |
| `deploy/` | Docker Compose for `go2rtc` and headless OrcaSlicer |

## Development

```sh
blood check && blood test
```

The web dashboard is embedded directly in the `bloodprint` binary. Run from the repo root (or copy `assets/fonts/`) to serve Space Grotesk and IBM Plex Mono; system fonts are used as fallback.

## License & Credits

[MIT License](LICENSE).

- **[Blood](https://github.com/anomalyco/blood)** — language and standard packages
- **[OrcaSlicer](https://github.com/OrcaSlicer/OrcaSlicer)** — headless slicing (external Docker/CLI)
- **[go2rtc](https://github.com/AlexxIT/go2rtc)** — camera streaming and snapshots (external container)
- **Fonts:** [Space Grotesk](assets/fonts/space-grotesk-LICENSE.txt) and [IBM Plex Mono](assets/fonts/ibm-plex-mono-LICENSE.txt) (SIL OFL 1.1)
- **Preview screenshots:** feature `#3DBenchy` by Creative Tools
