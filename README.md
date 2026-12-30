<img src="assets/icon.svg" width="64" height="64" alt="">

# bloodprint

A Blood (`0.0.28`) control-plane daemon, CLI, minimal web dashboard, and native MCP server for managing a **Bambu Lab X1C + AMS** in LAN Only + Developer Mode over Tailscale.

## Architecture

- **`pkg/core`**: Shared domain types (`PrinterState`, `AmsUnit`/`AmsTray`, `SafetyState`, `PrintJob`, `PrintEvent`, `WebhookSub`), Bambu HMS alert decoder, and AMS slot matching.
- **`pkg/printer`**: Pure-Blood MQTT 3.1.1 client over statically linked AWS-LC (`x1c_tls.c`, TLS 1.2/1.3 + self-signed cert support), incremental Bambu `push_status` delta merger, `curl` FTPS `.gcode.3mf` uploader, and offline mock printer loop.
- **`pkg/store`**: `bsqlite` SQLite 3 persistence (`jobs`, monotonic-cursor `events`, `webhooks`, `safety_state`), AWS-LC AES-256-GCM encrypted credential storage (`master.key`), and live pub/sub event fan-out.
- **`pkg/slicer`**: Headless OrcaSlicer CLI runner (Docker or native `xvfb-run`), `.gcode.3mf` ZIP inspector (`Metadata/plate_*.png` thumbnail + slice stats extraction), `go2rtc` camera snapshot client, and `go2rtc.yaml` generator.
- **`pkg/server`**: REST API, SSE `/api/events/stream`, signed HMAC-SHA256 webhooks, 2-step print confirmation workflow (`prepare` -> `start`) with plate-clear & manual-approval gating, and a minimal placeholder web UI at `/`.
- **`pkg/mcp`**: Native Blood MCP server (`mcp`, `mcp.http`, `mcp.stdio`) exposing 13 tools and 4 resources over Streamable HTTP (`/mcp`) and stdio (`bloodprint mcp-stdio`).
- **`app/bloodprint`**: Unified `bloodprint` daemon + CLI binary.
- **`deploy/`**: Minimal `docker-compose.yml` for `go2rtc` (RTSPS -> WebRTC + JPEG snapshots) and headless OrcaSlicer CLI.

## Quick Start

```sh
# Build
blood build bloodprint.main -o ./bloodprint

# Try locally in mock mode
./bloodprint serve --mock

# Save encrypted X1C credentials and test live LAN connection
./bloodprint setup --host <X1C_IP> --serial <SERIAL> --code <LAN_ACCESS_CODE> --test

# Start daemon (dashboard: /, REST+SSE: /api/*, MCP HTTP: /mcp)
./bloodprint serve
```

See [deploy/README.md](deploy/README.md) for starting `go2rtc`, building the headless OrcaSlicer Docker image, and exposing `bloodprint` over Tailscale (`tailscale serve --bg --https=12443 http://127.0.0.1:8420`).
