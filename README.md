# LVM2 GUI Manager

A graphical user interface for managing LVM2 (Logical Volume Manager) on Linux systems.

## Features

- View physical disks, physical volumes, volume groups, and logical volumes
- Create, remove, and manage PVs, VGs, and LVs
- Resize and rename logical volumes
- User-friendly interface built with Qt

## Requirements

- Linux system with LVM2 installed
- Root/sudo access (required for LVM operations)
- Qt5 development libraries

## Building from Source

```bash
mkdir build
cd build
cmake ..
make

"
