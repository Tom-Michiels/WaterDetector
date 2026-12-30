cmake_minimum_required(VERSION 3.16)
# Use the same receiver, web UI and NVS format on the bedroom alarm.
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../gateway_node/main")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(bedroom_node)
