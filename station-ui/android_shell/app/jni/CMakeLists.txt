cmake_minimum_required(VERSION 3.10)

project(sui-android)

set(CMAKE_CXX_STANDARD 23)

# Add the main stationui stuff
message("SUI DIR: ${CMAKE_CURRENT_LIST_DIR}/../../../")
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../../../ ${CMAKE_BINARY_DIR}/sui-bin-dir)

# SDL sources are in a subfolder named "SDL"
#add_subdirectory(SDL)

# Compilation of companion libraries
#add_subdirectory(SDL_image)
#add_subdirectory(SDL_mixer)
#add_subdirectory(SDL_ttf)

# Your game and its CMakeLists.txt are in a subfolder named "src"
add_subdirectory(src)