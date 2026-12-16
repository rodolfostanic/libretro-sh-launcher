#!/bin/sh
# Example ROM (.sh) to run moonlight-qt on Raspberry Pi 5 (RePlayOS / Debian ARM64)
# Copy this file to /media/sd/roms/shlauncher/Moonlight.sh

# On Raspberry Pi 5, /dev/dri/card0 is V3D (3D only) and /dev/dri/card1 is KMS/display (vc4).
KMS_DEV="/dev/dri/card1"
if [ -e /dev/dri/by-path/platform-axi:gpu-card ]; then
    KMS_DEV=$(readlink -f /dev/dri/by-path/platform-axi:gpu-card)
fi

printf '{"device": "%s"}\n' "$KMS_DEV" > /tmp/moonlight-kms.json

export QT_QPA_PLATFORM=eglfs
export QT_QPA_EGLFS_ALWAYS_SET_MODE=1
export QT_QPA_EGLFS_KMS_CONFIG=/tmp/moonlight-kms.json

# Automatically select the USB Audio Codec as the audio output (ALSA/SDL2)
USB_CARD=$(awk -F'[][]' '/USB-Audio/{gsub(/ /,"",$2); print $2; exit}' /proc/asound/cards)
if [ -n "$USB_CARD" ]; then
    export SDL_AUDIODRIVER=alsa
    export AUDIODEV="plughw:CARD=${USB_CARD},DEV=0"
fi

exec moonlight-qt
