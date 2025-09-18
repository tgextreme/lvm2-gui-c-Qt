# LVM Manager

LVM Manager is a graphical application for managing Logical Volume Management (LVM) on Linux systems. It provides an intuitive interface for handling physical volumes (PV), volume groups (VG), and logical volumes (LV).

## Features

- List available hard drives and their partitions.
- Manage physical volumes: create, delete, and list PVs.
- Manage volume groups: create, delete, and list VGs.
- Manage logical volumes: create, delete, and list LVs.
- User-friendly graphical interface built with Qt.

## Requirements

- Qt 5 or later
- CMake
- LVM2 utilities installed on your system

## Installation

1. Clone the repository:
   ```
   git clone <repository-url>
   cd lvm-manager
   ```

2. Create a build directory and navigate into it:
   ```
   mkdir build
   cd build
   ```

3. Run CMake to configure the project:
   ```
   cmake ..
   ```

4. Build the application:
   ```
   make
   ```

5. Run the application:
   ```
   ./lvm-manager
   ```

## Usage

Upon launching the application, you will see a list of available disks. You can select a disk to view its physical volumes, volume groups, and logical volumes. Use the provided options to create, delete, or modify these volumes as needed.

## About

Software created by Tomás González Domínguez.

## Resources

- Icons and images used in the application are sourced from licensed repositories, including Pixabay.# lvm2-gui-c-Qt
# lvm2-gui-c-Qt
# lvm2-gui-c-Qt
