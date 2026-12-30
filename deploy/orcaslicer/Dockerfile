FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

ARG ORCA_VERSION=2.5.5
ARG ORCA_APPIMAGE_URL="https://github.com/OrcaSlicer/OrcaSlicer/releases/download/v${ORCA_VERSION}/OrcaSlicer_Linux_AppImage_Ubuntu2404_V${ORCA_VERSION}.AppImage"

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    curl \
    xvfb \
    xauth \
    libegl1 \
    libgl1 \
    libglu1-mesa \
    libosmesa6 \
    libgtk-3-0t64 \
    libwebkit2gtk-4.1-0 \
    libgstreamer1.0-0 \
    libgstreamer-plugins-base1.0-0 \
    libglib2.0-0t64 \
    libnss3 \
    libasound2t64 \
    libsecret-1-0 \
    libxkbcommon0 \
    libxcomposite1 \
    libxdamage1 \
    libxrandr2 \
    libxtst6 \
    libxss1 \
    libatk-bridge2.0-0t64 \
    libcups2t64 \
    libdrm2 \
    libgbm1 \
    libpango-1.0-0 \
    libcairo2 \
    fonts-dejavu-core \
    && rm -rf /var/lib/apt/lists/*

RUN mkdir -p /opt /work /profiles \
    && curl -fsSL "${ORCA_APPIMAGE_URL}" -o /tmp/OrcaSlicer.AppImage \
    && chmod +x /tmp/OrcaSlicer.AppImage \
    && cd /tmp \
    && /tmp/OrcaSlicer.AppImage --appimage-extract \
    && mv /tmp/squashfs-root /opt/orcaslicer \
    && chmod -R a+rX /opt/orcaslicer \
    && rm -f /tmp/OrcaSlicer.AppImage

RUN printf '#!/bin/sh\nset -eu\nexec /opt/orcaslicer/AppRun "$@"\n' \
    > /usr/local/bin/orca-entrypoint.sh \
    && chmod +x /usr/local/bin/orca-entrypoint.sh

WORKDIR /work

ENTRYPOINT ["/usr/local/bin/orca-entrypoint.sh"]
