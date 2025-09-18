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

# Basic build tools
sudo apt-get install build-essential cmake

# Qt5 libraries
sudo apt-get install qt5-default qtbase5-dev qttools5-dev

# LVM2 tools
sudo apt-get install lvm2

# Filesystem formatting tools
sudo apt-get install e2fsprogs btrfs-progs xfsprogs

# Qt widget development library
sudo apt-get install libqt5widgets5

# Partition and filesystem detection utilities
sudo apt-get install util-linux blkid parted
mkdir build
cd build
cmake ..
make

"
