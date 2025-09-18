cmake_minimum_required(VERSION 3.5)
project(lvm-manager LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 COMPONENTS Widgets REQUIRED)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

# Source files
set(SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/gui/volume_editor.cpp
    src/lvm/pv_manager.cpp
    src/lvm/vg_manager.cpp
    src/lvm/lv_manager.cpp
    src/utils/disk_utils.cpp
    src/utils/fs_utils.cpp
)

# Header files
set(HEADERS
    src/mainwindow.h
    src/gui/volume_editor.h
    src/lvm/pv_manager.h
    src/lvm/vg_manager.h
    src/lvm/lv_manager.h
    src/lvm/lvm_utils.h
    src/utils/disk_utils.h
    src/utils/log_utils.h
    src/utils/fs_utils.h
)

# Resources
set(RESOURCES
    resources/resources.qrc
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS} ${RESOURCES})

# Link libraries
target_link_libraries(${PROJECT_NAME} Qt5::Widgets)

# Install
install(TARGETS ${PROJECT_NAME} DESTINATION bin)
