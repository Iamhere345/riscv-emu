cmake_minimum_required(VERSION 4.0)
project(riscv_emu C)

set(CMAKE_C_STANDARD 11)

include_directories(src)

add_executable(riscv_emu
        src/rv32.c
        src/rv32.h
        src/types.h
        src/main.c)
