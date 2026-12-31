# Buildroot

| File | What it is |
|---|---|
| `buildroot-smartwindow.patch` | All the Buildroot changes in one patch |
| `smartwindow_defconfig` | The Buildroot configuration |
| `smartwindow-kernel.fragment` | Kernel options: I2C, 1-Wire |
| `config.txt`, `cmdline.txt` | Boot settings of the Raspberry Pi |
| `patches/linux/` | Kernel patch: turns on the serial console on pins 8 and 10 |
| `rootfs-overlay/` | Files copied into the image: start scripts, network, settings |
| `wpa_supplicant.conf.example` | Wi-Fi settings, without a password |

## The patch

Source: the Buildroot package we received in the course, `rpi-buildroot-2026.08`.
The patch adds:

- `package/smartwindow/`: the package. It downloads the program from this repository,
  checks its hash, builds it and puts it in the image as `/usr/bin/smartwindow`
- one line in `package/Config.in`, so the package appears in the menu, under Target packages
- `board/smartwindow/`: boot settings, kernel options and the root filesystem overlay
- `configs/smartwindow_defconfig`

The version of the program is the commit in `SMARTWINDOW_VERSION`, in `smartwindow.mk`.
To build a newer commit, change it there, and update `smartwindow.hash`.

## Build the image

    cd ~
    git clone https://github.com/MeirRev/smartwindow
    cd rpi-buildroot-2026.08
    patch -p1 < ~/smartwindow/br/buildroot-smartwindow.patch
    chmod +x board/smartwindow/rootfs-overlay/etc/init.d/*
    make smartwindow_defconfig
    make

For Wi-Fi, before the last `make`: copy `board/smartwindow/wpa_supplicant.conf.example` to
`board/smartwindow/rootfs-overlay/etc/wpa_supplicant.conf` and write the name and the
password of the network.

The image is `output/images/sdcard.img`. The program starts by itself at boot.

The other files in this folder are the same ones, with paths that fit the development VM.
