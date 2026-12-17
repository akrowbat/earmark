cmake_minimum_required(VERSION 3.18)
project(earmark VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(earmark
  main.cpp
  modules/config.cpp
  modules/filetype.cpp
  modules/interactive.cpp
)

target_compile_options(earmark PRIVATE -Wall -Wextra -Wno-unused-parameter)
target_compile_definitions(earmark PRIVATE EARMARK_VERSION="${PROJECT_VERSION}")

# Include libmagic
find_path(LIBMAGIC_INCLUDE_DIR magic.h REQUIRED)
find_library(LIBMAGIC_LIBRARY magic REQUIRED)
target_include_directories(earmark PRIVATE ${LIBMAGIC_INCLUDE_DIR})
target_link_libraries(earmark PRIVATE ${LIBMAGIC_LIBRARY})

# Include TagLib headers - try both system and local install locations
find_path(TAGLIB_INCLUDE_DIR
  NAMES taglib/fileref.h
  PATHS /usr/include /usr/local/include
  REQUIRED
)
target_include_directories(earmark PRIVATE ${TAGLIB_INCLUDE_DIR})

# Find and link TagLib
find_library(TAGLIB_LIBRARY
  NAMES tag taglib
  PATHS /usr/lib /usr/local/lib
  REQUIRED
)

# Link required libraries
find_package(ZLIB REQUIRED)
target_link_libraries(earmark PRIVATE
  ${TAGLIB_LIBRARY}
  ${LIBMAGIC_LIBRARY}
  ZLIB::ZLIB
)

install(TARGETS earmark RUNTIME DESTINATION bin)

# Install man page
install(FILES man/earmark.1 DESTINATION share/man/man1)

# Install completion scripts
install(FILES completions/earmark.bash DESTINATION share/bash-completion/completions RENAME earmark)
install(FILES completions/_earmark DESTINATION share/zsh/site-functions RENAME _earmark)
install(FILES completions/earmark.fish DESTINATION share/fish/vendor_completions.d RENAME earmark.fish)

# Add a simple 'install' target alias (for make convenience via CMake)
add_custom_target(install-all
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target install
    COMMENT "Build and install earmark and resources"
)
