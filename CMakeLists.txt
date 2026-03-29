cmake_minimum_required(VERSION 3.20)
project(p2p-control VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# vcpkg dependencies
find_package(imgui CONFIG REQUIRED)
find_package(libjpeg-turbo CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

# Source files
set(SOURCES
    src/main.cpp
    src/App.cpp
    src/net/TcpSocket.cpp
    src/net/SignalClient.cpp
    src/net/P2PStream.cpp
    src/capture/DxgiCapture.cpp
    src/capture/DirtyCheck.cpp
    src/codec/JpegEncoder.cpp
    src/codec/JpegDecoder.cpp
    src/input/InputInjector.cpp
    src/controlled/ControlledSession.cpp
    src/controller/ControllerSession.cpp
    src/ui/MainWindow.cpp
    src/ui/InfoPanel.cpp
    src/ui/ConnectPanel.cpp
    src/ui/DeviceListPanel.cpp
    src/ui/LogPanel.cpp
)

add_executable(p2p-control WIN32 ${SOURCES})

target_include_directories(p2p-control PRIVATE src)

target_link_libraries(p2p-control PRIVATE
    imgui::imgui
    $<IF:$<TARGET_EXISTS:libjpeg-turbo::turbojpeg>,libjpeg-turbo::turbojpeg,libjpeg-turbo::turbojpeg-static>
    nlohmann_json::nlohmann_json
    d3d11
    dxgi
    ws2_32
    dwmapi
)

# Windows subsystem already set by WIN32 flag on add_executable
target_compile_definitions(p2p-control PRIVATE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
    UNICODE
    _UNICODE
)

# Warnings
if(MSVC)
    target_compile_options(p2p-control PRIVATE /W3 /wd4996)
endif()
