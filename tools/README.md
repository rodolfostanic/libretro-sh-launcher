# Tools

## `drm_snap.c`

Minimal utility to capture the active Linux DRM/KMS framebuffer to a `.ppm` image on RePlayOS (Raspberry Pi 5 / `vc4-kms-v3d`), where `/dev/fb0` is blanked while `replay.service` holds DRM master.

### Build & Run (on RePlayOS as `root`)

```sh
gcc -O2 -Wall -Wextra tools/drm_snap.c -o drm_snap
./drm_snap /dev/dri/card1 /tmp/snap.ppm
```

### Convert to 4:3 PNG on macOS

RePlayOS CRT super-resolution outputs `2560x240`; `sips` can convert and scale it to `4:3`:

```sh
sips -s format png snap.ppm --out snap_raw.png
sips -z 960 1280 snap_raw.png --out snap_4x3.png
```
