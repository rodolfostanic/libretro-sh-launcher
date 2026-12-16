[English](README.md) | **Português (Brasil)**

# SH Launcher (Libretro Core para RePlayOS)

Core Libretro minimalista em C para Linux que executa arquivos `.sh` como ROMs, projetado para rodar aplicações nativas em **DRM/KMS** (como o `moonlight-qt`) no **RePlayOS (Raspberry Pi 5 / Debian ARM64)**.

## Screenshots

| Menu Systems | SH Launcher |
| --- | --- |
| ![RePlayOS Systems](docs/images/replayos-systems.png) | ![SH Launcher](docs/images/replayos-sh-launcher.png) |

## Como funciona

O RePlayOS mantém controle exclusivo da saída de vídeo (DRM/KMS), áudio e controles enquanto o serviço `replay.service` está ativo. Ao abrir uma ROM `.sh`, o core:

1. Recebe o caminho completo do arquivo `.sh` via `retro_load_game`.
2. Dispara uma *unit* transiente com `systemd-run --collect` (fora do *cgroup* do `replay.service`).
3. Para o frontend (`systemctl stop replay.service`), executa o `.sh` com acesso exclusivo ao hardware e, ao encerrar, inicia novamente o frontend (`systemctl start replay.service`).

## Compilação

### Opção 1: Diretamente no Raspberry Pi 5 (ARM64)
```sh
make
```
Isso gera o arquivo `shlauncher_libretro.so`.

### Opção 2: A partir do macOS / Linux x86_64 usando Docker (Debian ARM64)
Para garantir compatibilidade binária com a `glibc` do Debian no Raspberry Pi 5:
```sh
docker run --rm --platform linux/arm64 -v "$PWD:/src" -w /src debian:bookworm-slim \
  sh -c "apt-get update && apt-get install -y --no-install-recommends build-essential && make"
```

## Instalação no RePlayOS

1. Pare o serviço do RePlayOS via SSH:
   ```sh
   systemctl stop replay.service
   ```
2. Copie os dois arquivos para `/opt/replay/cores/` (diretamente na pasta, sem subpastas):
   ```sh
   scp shlauncher_libretro.so shlauncher_libretro.cfg root@replay.local:/opt/replay/cores/
   ```
3. Inicie o serviço novamente:
   ```sh
   systemctl start replay.service
   ```
4. Coloque seus scripts `.sh` na pasta de ROMs criada pelo RePlayOS (`roms/shlauncher/`). Por exemplo, copie `examples/moonlight-qt.sh` como `roms/shlauncher/Moonlight.sh`.

## Troubleshooting

- Ative `System > Log level > Warn` (ou `Info`/`Debug`) no RePlayOS e consulte `/var/log/replay.log`.
- Se o `moonlight-qt` não abrir por falta de permissão no `systemd-run`/`systemctl` (caso o `replay.service` não rode como `root`), configure `NOPASSWD` no `sudo` ou ajuste a unidade de serviço.
