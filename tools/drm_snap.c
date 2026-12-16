/**
 * drm_snap.c - Capture the active Linux DRM/KMS framebuffer to a PPM image.
 *
 * Useful on RePlayOS (Raspberry Pi 5 / vc4-kms-v3d) where the frontend holds
 * DRM master and fbdev (/dev/fb0) is blanked. Requires root (CAP_SYS_ADMIN).
 *
 * Build:
 *   gcc -O2 -Wall -Wextra tools/drm_snap.c -o drm_snap
 *
 * Usage:
 *   ./drm_snap [drm_device] [output.ppm]
 *   Defaults: /dev/dri/card1 /tmp/snap.ppm
 */

#include <drm/drm.h>
#include <drm/drm_mode.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

int main(int argc, char **argv) {
    const char *dev = argc > 1 ? argv[1] : "/dev/dri/card1";
    const char *out = argc > 2 ? argv[2] : "/tmp/snap.ppm";

    int fd = open(dev, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return 1;
    }

    struct drm_set_client_cap cap = { DRM_CLIENT_CAP_UNIVERSAL_PLANES, 1 };
    ioctl(fd, DRM_IOCTL_SET_CLIENT_CAP, &cap);

    struct drm_mode_get_plane_res pres = {0};
    if (ioctl(fd, DRM_IOCTL_MODE_GETPLANERESOURCES, &pres) < 0) {
        perror("DRM_IOCTL_MODE_GETPLANERESOURCES");
        close(fd);
        return 1;
    }

    uint32_t *planes = calloc(pres.count_planes, sizeof(uint32_t));
    if (!planes) {
        perror("calloc");
        close(fd);
        return 1;
    }
    pres.plane_id_ptr = (uint64_t)(uintptr_t)planes;
    if (ioctl(fd, DRM_IOCTL_MODE_GETPLANERESOURCES, &pres) < 0) {
        perror("DRM_IOCTL_MODE_GETPLANERESOURCES");
        free(planes);
        close(fd);
        return 1;
    }

    uint32_t fb_id = 0;
    for (uint32_t i = 0; i < pres.count_planes; i++) {
        struct drm_mode_get_plane p = {0};
        p.plane_id = planes[i];
        if (ioctl(fd, DRM_IOCTL_MODE_GETPLANE, &p) == 0 && p.fb_id != 0) {
            fb_id = p.fb_id;
            break;
        }
    }
    free(planes);

    if (!fb_id) {
        fprintf(stderr, "No active plane framebuffer found on %s\n", dev);
        close(fd);
        return 1;
    }

    struct drm_mode_fb_cmd2 fb2 = {0};
    fb2.fb_id = fb_id;
    if (ioctl(fd, DRM_IOCTL_MODE_GETFB2, &fb2) < 0) {
        perror("DRM_IOCTL_MODE_GETFB2");
        close(fd);
        return 1;
    }

    struct drm_prime_handle prime = {0};
    prime.handle = fb2.handles[0];
    prime.flags = DRM_CLOEXEC;
    if (ioctl(fd, DRM_IOCTL_PRIME_HANDLE_TO_FD, &prime) < 0) {
        perror("DRM_IOCTL_PRIME_HANDLE_TO_FD");
        close(fd);
        return 1;
    }

    size_t map_size = (size_t)fb2.pitches[0] * fb2.height + fb2.offsets[0];
    uint8_t *map = mmap(NULL, map_size, PROT_READ, MAP_SHARED, prime.fd, 0);
    if (map == MAP_FAILED) {
        perror("mmap");
        close(prime.fd);
        close(fd);
        return 1;
    }

    FILE *f = fopen(out, "wb");
    if (!f) {
        perror("fopen");
        munmap(map, map_size);
        close(prime.fd);
        close(fd);
        return 1;
    }

    uint8_t *rowbuf = malloc((size_t)fb2.width * 3);
    if (!rowbuf) {
        perror("malloc");
        fclose(f);
        munmap(map, map_size);
        close(prime.fd);
        close(fd);
        return 1;
    }

    fprintf(f, "P6\n%u %u\n255\n", fb2.width, fb2.height);
    for (uint32_t y = 0; y < fb2.height; y++) {
        const uint8_t *src = map + fb2.offsets[0] + (size_t)y * fb2.pitches[0];
        for (uint32_t x = 0; x < fb2.width; x++) {
            /* XR24 / AR24 little-endian: B, G, R, X */
            rowbuf[x * 3 + 0] = src[x * 4 + 2];
            rowbuf[x * 3 + 1] = src[x * 4 + 1];
            rowbuf[x * 3 + 2] = src[x * 4 + 0];
        }
        fwrite(rowbuf, 1, (size_t)fb2.width * 3, f);
    }

    free(rowbuf);
    fclose(f);
    munmap(map, map_size);
    close(prime.fd);
    close(fd);
    return 0;
}
