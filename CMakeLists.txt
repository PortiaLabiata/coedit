cmake_minimum_required(VERSION 3.12)
project(coedit LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(
	-Werror
	-Wall
	-Wextra
	-g
)

add_subdirectory(soem)
add_executable(coedit io.c main.c ui.c print.c strbuf.c)
target_link_libraries(coedit PUBLIC ncurses soem pthread)
