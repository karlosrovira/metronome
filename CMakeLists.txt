cmake_minimum_required(VERSION 3.20)

project(metronome
  VERSION 0.5
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(RAYLIB_LIBS raylib GL m pthread dl rt X11)

configure_file(
  ${PROJECT_SOURCE_DIR}/config.h.in
  ${PROJECT_BINARY_DIR}/generated/config.h
)

#find_package(OpenGL REQUIRED)
find_package(X11 REQUIRED)

add_executable(${PROJECT_NAME}
  src/main.cpp
)

target_include_directories(${PROJECT_NAME}
  PRIVATE ${PROJECT_SOURCE_DIR}/include
          ${PROJECT_BINARY_DIR}/generated
)

target_link_directories(${PROJECT_NAME}
  PRIVATE ${PROJECT_SOURCE_DIR}/lib
)

target_link_libraries(${PROJECT_NAME}
  PUBLIC ${RAYLIB_LIBS}
)

install(TARGETS metronome
  DESTINATION bin)
install(FILES "${PROJECT_SOURCE_DIR}/media/metronome-icon.png"
	      "${PROJECT_SOURCE_DIR}/media/click-sound.mp3"
  DESTINATION data/metronome
)
