cmake_minimum_required(VERSION 3.10)

project(pedalboard-project)

add_executable(pedalboard-project
    main.c
    i2c_codec/i2c_codec.c
    pedalboard_cli/pedalboard_cli.c
)

target_include_directories(pedalboard-project PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

install(TARGETS pedalboard-project
    RUNTIME DESTINATION bin
)