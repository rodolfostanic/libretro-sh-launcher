#!/bin/sh
# Exemplo de ROM (.sh) para rodar o moonlight-qt no Raspberry Pi 5 (RePlayOS / Debian ARM64)
# Copie este arquivo para /media/sd/roms/shlauncher/Moonlight.sh

# No Raspberry Pi 5, /dev/dri/card0 é o V3D (apenas 3D) e /dev/dri/card1 é o KMS/display (vc4).
KMS_DEV="/dev/dri/card1"
if [ -e /dev/dri/by-path/platform-axi:gpu-card ]; then
    KMS_DEV=$(readlink -f /dev/dri/by-path/platform-axi:gpu-card)
fi

printf '{"device": "%s"}\n' "$KMS_DEV" > /tmp/moonlight-kms.json

export QT_QPA_PLATFORM=eglfs
export QT_QPA_EGLFS_ALWAYS_SET_MODE=1
export QT_QPA_EGLFS_KMS_CONFIG=/tmp/moonlight-kms.json

# Seleciona automaticamente o USB Audio Codec como saída de som (ALSA/SDL2)
USB_CARD=$(awk -F'[][]' '/USB-Audio/{gsub(/ /,"",$2); print $2; exit}' /proc/asound/cards)
if [ -n "$USB_CARD" ]; then
    export SDL_AUDIODRIVER=alsa
    export AUDIODEV="plughw:CARD=${USB_CARD},DEV=0"
fi

exec moonlight-qt
