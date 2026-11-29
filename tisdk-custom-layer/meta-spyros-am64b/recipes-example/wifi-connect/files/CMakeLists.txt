cmake_minimum_required(VERSION 3.10)

project(wifi_connect)

add_executable(wifi_connect
    main.c
    board_temp/board_temp.c
    wpa_control/wifi_connect.cpp
    server_app/server_app.cpp
    rproc_app/rproc_app.cpp
    movement_tracker/movement_tracker.cpp   
)

target_include_directories(wifi_connect PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

install(TARGETS wifi_connect
    RUNTIME DESTINATION bin
)