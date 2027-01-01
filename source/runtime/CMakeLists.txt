# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      CMakeLists.txt
#       Purpose :   The PC version : source/shared/runtime, with SDL 3.
#       Date :      11th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       A file in source/ here is used instead of the one with its name there, or as well.
#
cmake_minimum_required(VERSION 3.13)
project(runtime C)
set(WINDOW_TITLE "Launcher")
if (NOT EXISTS ${ROOTDIR}/shared/environment/parts.cmake)
    execute_process(COMMAND git submodule update --init source/shared WORKING_DIRECTORY ${ROOTDIR}/..)
endif()
set(RUNTIME_OWN_ARGUMENTS ON)
set(RUNTIME_WARNINGS -Wall -Wno-unused-variable -Wno-unused-function -Werror -Wno-char-subscripts -Wno-format-truncation)
include(${ROOTDIR}/shared/runtime/runtime.cmake)
