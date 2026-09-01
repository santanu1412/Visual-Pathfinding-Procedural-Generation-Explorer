cmake_minimum_required(VERSION 3.14)
project(PathForge
    VERSION   1.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ── Compiler warnings ───────────────────────────────────────────────────────
if(MSVC)
    set(WARNING_FLAGS /W4 /permissive-)
else()
    set(WARNING_FLAGS
        -Wall -Wextra -Wpedantic
        -Wshadow -Wconversion -Wsign-conversion
        -Wnon-virtual-dtor -Wold-style-cast
        -Woverloaded-virtual -Wnull-dereference
    )
endif()

include(FetchContent)

# ── SFML 3.1.0 ──────────────────────────────────────────────────────────────
message(STATUS "Fetching SFML 3.1.0...")
FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG        3.1.0
    GIT_SHALLOW    TRUE
)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_DOC      OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SFML)

# ── Dear ImGui (source only) ────────────────────────────────────────────────
message(STATUS "Fetching Dear ImGui...")
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.91.5
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(imgui)

# ── ImGui-SFML (targets SFML 3) ─────────────────────────────────────────────
message(STATUS "Fetching ImGui-SFML...")
FetchContent_Declare(
    ImGui-SFML
    GIT_REPOSITORY https://github.com/SFML/imgui-sfml.git
    GIT_TAG        v3.0
    GIT_SHALLOW    TRUE
)
set(IMGUI_DIR           ${imgui_SOURCE_DIR} CACHE PATH "" FORCE)
set(IMGUI_SFML_FIND_SFML OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(ImGui-SFML)

# ── Executable ───────────────────────────────────────────────────────────────
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(PathForge ${SOURCES})

target_include_directories(PathForge PRIVATE include)

target_compile_definitions(PathForge PRIVATE
    PATHFORGE_VERSION="${PROJECT_VERSION}"
)

target_compile_options(PathForge PRIVATE ${WARNING_FLAGS})

target_link_libraries(PathForge PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
    ImGui-SFML::ImGui-SFML
)

# ── Install ──────────────────────────────────────────────────────────────────
include(GNUInstallDirs)
install(TARGETS PathForge
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# ── Testing (opt-in via -DBUILD_TESTING=ON) ──────────────────────────────────
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
