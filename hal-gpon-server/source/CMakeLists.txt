# Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
# Licensed under the Apache License, Version 2.0
##############################################################################################


project(json-rpc-test)
find_package(PkgConfig REQUIRED)

#TEST - HAL Server test application
add_executable(test_json_hal_srv  gpon_hal_server.c)

if(JSON_SCHEMA_VALIDATION_ENABLED)
target_compile_definitions(json_hal_server  PUBLIC -DJSON_SCHEMA_VALIDATION_ENABLED)
endif(JSON_SCHEMA_VALIDATION_ENABLED)
unset(JSON_SCHEMA_VALIDATION_ENABLED)

add_library(json_hal_server_llgpon  SHARED    ${CMAKE_CURRENT_SOURCE_DIR}/../gpon-server/gpon_json_hal_server.c )
target_include_directories(test_json_hal_srv PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../ )

target_link_libraries(test_json_hal_srv
    json_hal_server json_hal_server_llgpon
    pthread -ljson-c )

install(TARGETS test_json_hal_srv
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
