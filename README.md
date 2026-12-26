<p align="center">
  <img src="sce_sys/icon0.png" alt="Lightbar Studio Logo" width="160" />
</p>

<h1 align="center">Lightbar Studio</h1>

<p align="center">
  <strong>DualShock 4 Lightbar Customization Utility for Jailbroken PlayStation 4</strong>
</p>

---

## Overview

**Lightbar Studio** is a native PlayStation 4 homebrew application (`.pkg`) built with the OpenOrbis PS4 Toolchain. It allows users to customize and control the DualShock 4 controller's RGB lightbar directly from their console.

## Features

- **Custom RGB Control** — Set static colors or switch between built-in lighting effects.
- **Native PS4 UI** — Clean, responsive interface designed for controller navigation.
- **Standalone PKG** — Easy to install via GoldHEN Package Installer.

## Installation

1. Download the latest `Lightbar_Customizer.pkg` from the **Releases** or **Actions** tab.
2. Copy the `.pkg` file to the root of a USB drive (exFAT or FAT32).
3. Plug the USB drive into your jailbroken PS4.
4. Open **GoldHEN** -> **Package Installer** and install `Lightbar_Customizer.pkg`.

## Building from Source

This project uses the [OpenOrbis PS4 Toolchain](https://github.com) and includes an automated GitHub Actions workflow (`.github/workflows/build_pkg.yml`).

```bash
export OO_PS4_TOOLCHAIN=/path/to/OpenOrbis-PS4-Toolchain
make clean && make
```

## Credits

- **Developer:** [shcrypta27](https://github.com)
- **Toolchain:** OpenOrbis PS4 Toolchain
