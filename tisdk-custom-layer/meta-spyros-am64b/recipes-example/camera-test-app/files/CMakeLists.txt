cmake_minimum_required(VERSION 3.10)

project(camera-test-app LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Debug)

find_package(OpenCV REQUIRED COMPONENTS
    core
    imgproc
    videoio
    objdetect
    highgui
)

add_executable(camera-test-app main.cpp)

target_include_directories(camera-test-app  PRIVATE
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(camera-test-app  PRIVATE
    ${OpenCV_LIBS}
)

install(TARGETS camera-test-app
    RUNTIME DESTINATION bin
)