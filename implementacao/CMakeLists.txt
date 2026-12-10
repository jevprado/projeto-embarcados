cmake_minimum_required(VERSION 3.16)

# Compila só main e as dependências dela (sem Wi-Fi, HTTP etc.)
set(COMPONENTS main)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(deckmacro_ble)
