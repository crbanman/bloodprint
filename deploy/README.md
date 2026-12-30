# Deploying bloodprint

This directory provides the companion services for running `bloodprint` with a Bambu Lab X1C on your LAN.

## 1. Prepare `go2rtc` camera streaming

Copy the example config (or let `bloodprint` write it automatically when you configure your printer):

```sh
mkdir -p ../data/go2rtc
cp go2rtc.yaml.example ../data/go2rtc/go2rtc.yaml
# Edit ../data/go2rtc/go2rtc.yaml with your X1C IP and LAN access code
```

Start `go2rtc` (uses `network_mode: host` so WebRTC and local LAN RTSPS work cleanly):

```sh
docker compose up -d go2rtc
```

Verify the snapshot endpoint locally:

```sh
curl -fsS "http://127.0.0.1:1984/api/frame.jpeg?src=x1c" -o /tmp/x1c.jpg
```

## 2. Build the headless OrcaSlicer CLI image

`orcaslicer` is placed under the `slicer` compose profile so `docker compose up -d` does not leave an idle container running. Build the image once; `bloodprint` invokes it on demand with `docker run --rm`:

```sh
docker compose build orcaslicer
```

To override the OrcaSlicer release version or AppImage URL:

```sh
docker compose build \
  --build-arg ORCA_VERSION=2.5.5 \
  orcaslicer
```

OrcaSlicer `2.5.5` packages vendor profiles in `.opc` bundles inside the AppImage; populate `../data/orca-profiles/system/` once with the unpacked Bambu Lab (`BBL`) system JSON profiles from the matching OrcaSlicer tag so CLI slicing resolves all `"inherits"` chains cleanly:

```sh
mkdir -p ../data/orca-profiles/system
git clone --depth 1 --filter=blob:none --sparse --branch v2.5.5 https://github.com/OrcaSlicer/OrcaSlicer.git /tmp/orca-bbl
git -C /tmp/orca-bbl sparse-checkout set --no-cone /resources/profiles/BBL.json /resources/profiles/BBL/
cp /tmp/orca-bbl/resources/profiles/BBL.json ../data/orca-profiles/system/BBL.json
cp -r /tmp/orca-bbl/resources/profiles/BBL ../data/orca-profiles/system/BBL
rm -rf /tmp/orca-bbl
```

## 3. Run `bloodprint serve`

From the repository root:

```sh
blood run app/bloodprint -- serve
```

By default, `bloodprint` binds to `127.0.0.1:8420`, reads camera streams from `http://127.0.0.1:1984`, and invokes `bloodprint-orcaslicer:latest` in `docker` mode.

## 4. Expose securely over Tailscale

Serve the local `bloodprint` web UI, API, and `/mcp` endpoint privately on your tailnet with automatic HTTPS (pick an unused HTTPS port so you don't overwrite an existing `tailscale serve` binding on 443):

```sh
tailscale serve --bg --https=12443 http://127.0.0.1:8420
tailscale serve --bg --https=12443 --set-path=/go2rtc http://127.0.0.1:1984
```

Check status or tear down later:

```sh
tailscale serve status
tailscale serve --https=12443 off
```
