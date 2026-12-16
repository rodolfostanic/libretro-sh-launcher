**English** | [Português (Brasil)](README.pt-BR.md)

# SH Launcher (Libretro Core for RePlayOS)

Minimalist C Libretro core for Linux that launches `.sh` files as ROMs, designed to run native **DRM/KMS** applications (such as `moonlight-qt`) on **RePlayOS (Raspberry Pi 5 / Debian ARM64)**.

## Screenshots

| Systems Menu | SH Launcher |
| --- | --- |
| ![RePlayOS Systems](docs/images/replayos-systems.png) | ![SH Launcher](docs/images/replayos-sh-launcher.png) |

## How It Works

RePlayOS holds exclusive control over video output (DRM/KMS), audio, and controllers while `replay.service` is running. When a `.sh` ROM is opened, the core:

1. Receives the full path to the `.sh` file via `retro_load_game`.
2. Spawns a transient unit using `systemd-run --collect` (outside the `replay.service` cgroup).
3. Stops the frontend (`systemctl stop replay.service`), runs the `.sh` script with exclusive hardware access, and starts the frontend again (`systemctl start replay.service`) when the script exits.

## Building

### Option 1: Directly on Raspberry Pi 5 (ARM64)
```sh
make
```
This builds `shlauncher_libretro.so`.

### Option 2: From macOS / Linux x86_64 using Docker (Debian ARM64)
To ensure binary compatibility with Debian's `glibc` on Raspberry Pi 5:
```sh
docker run --rm --platform linux/arm64 -v "$PWD:/src" -w /src debian:bookworm-slim \
  sh -c "apt-get update && apt-get install -y --no-install-recommends build-essential && make"
```

## Installing on RePlayOS

1. Stop the RePlayOS service via SSH:
   ```sh
   systemctl stop replay.service
   ```
2. Copy both files directly into `/opt/replay/cores/` (no subdirectories):
   ```sh
   scp shlauncher_libretro.so shlauncher_libretro.cfg root@replay.local:/opt/replay/cores/
   ```
3. Start the service again:
   ```sh
   systemctl start replay.service
   ```
4. Place your `.sh` scripts in the ROMs folder created by RePlayOS (`roms/shlauncher/`). For example, copy `examples/moonlight-qt.sh` as `roms/shlauncher/Moonlight.sh`.

## Troubleshooting

- Enable `System > Log level > Warn` (or `Info`/`Debug`) in RePlayOS and check `/var/log/replay.log`.
- If `moonlight-qt` fails to launch due to missing permissions for `systemd-run`/`systemctl` (in case `replay.service` does not run as `root`), configure `NOPASSWD` in `sudo` or adjust the systemd service unit.
