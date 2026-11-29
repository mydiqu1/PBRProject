
cmake_minimum_required(VERSION 3.21)

project(PBRProject)

# ============================================================
# Visual Studio 启动项目设置
# ============================================================

set(CMAKE_VS_STARTUP_PROJECT "PBRProject"
    CACHE STRING "Default startup project" FORCE
)

# ============================================================
# 编译器设置
# ============================================================

if(NOT WIN32)
    find_package(OpenGL REQUIRED)
    set(CMAKE_C_COMPILER "/usr/bin/gcc")
    set(CMAKE_CXX_COMPILER "/usr/bin/g++")
endif()

find_package(Freetype REQUIRED)

# ============================================================
# 自动收集源文件
# ============================================================

# 当前目录下的源文件
file(GLOB BASE_SOURCE_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cxx"
)

# 递归收集子目录下的源文件
file(GLOB_RECURSE SUB_SOURCE_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Common/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Common/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Common/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/Common/*.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cxx"
)

# ============================================================
# 自动收集头文件
# ============================================================

# 当前目录下的头文件
file(GLOB BASE_HEADER_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.hh"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.hxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.inl"
)

# 递归收集子目录下的头文件
file(GLOB_RECURSE SUB_HEADER_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Common/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Common/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Common/*.inl"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.inl"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.inl"
)

# ============================================================
# GLAD 文件
# ============================================================

set(GLAD_SOURCES
    "${THIRDPARTY_LIB}/glad/src/glad.c"
)

file(GLOB_RECURSE GLAD_HEADERS CONFIGURE_DEPENDS
    "${THIRDPARTY_LIB}/glad/include/*.h"
)

# ============================================================
# 自动收集 Shader 文件
# ============================================================

file(GLOB_RECURSE SHADER_FILES CONFIGURE_DEPENDS
    LIST_DIRECTORIES false
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*"
)

# Shader 文件仅用于项目展示，不参与 C++ 编译
if(SHADER_FILES)
    set_source_files_properties(
        ${SHADER_FILES}
        PROPERTIES HEADER_FILE_ONLY TRUE
    )
endif()

# ============================================================
# 合并所有源文件和头文件
# ============================================================

set(SOURCE_FILES
    ${BASE_SOURCE_FILES}
    ${SUB_SOURCE_FILES}
    ${GLAD_SOURCES}
)

set(HEADER_FILES
    ${BASE_HEADER_FILES}
    ${SUB_HEADER_FILES}
    ${GLAD_HEADERS}
)

# ============================================================
# 创建可执行程序
# ============================================================

add_executable(PBRProject
    ${SOURCE_FILES}
    ${HEADER_FILES}
    ${SHADER_FILES}
)

# ============================================================
# Visual Studio 文件自动分组
# ============================================================

# 源文件按实际目录结构分组
source_group(
    TREE "${CMAKE_CURRENT_SOURCE_DIR}"
    PREFIX "Source Files"
    FILES
        ${BASE_SOURCE_FILES}
        ${SUB_SOURCE_FILES}
)

# 头文件按实际目录结构分组
source_group(
    TREE "${CMAKE_CURRENT_SOURCE_DIR}"
    PREFIX "Header Files"
    FILES
        ${BASE_HEADER_FILES}
        ${SUB_HEADER_FILES}
)

# Shader 文件按实际目录结构分组
if(SHADER_FILES)
    source_group(
        TREE "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        PREFIX "Shaders"
        FILES ${SHADER_FILES}
    )
endif()

# GLAD 单独分组
source_group(
    "ThirdParty\\GLAD\\Source Files"
    FILES ${GLAD_SOURCES}
)

source_group(
    "ThirdParty\\GLAD\\Header Files"
    FILES ${GLAD_HEADERS}
)

# ============================================================
# 编译特性设置
# ============================================================

target_compile_features(PBRProject PUBLIC cxx_std_17)

target_compile_definitions(PBRProject PRIVATE
    _UNICODE
    PROJECT_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/"
)

# ============================================================
# 资源目录设置
# ============================================================

set(RESOURCE_DIR
    "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/resources"
)

target_compile_definitions(PBRProject PRIVATE
    PROJECT_RESOURCE_DIR="${RESOURCE_DIR}"
)

# ============================================================
# 跨平台编译选项
# ============================================================

if(WIN32)
    target_compile_options(PBRProject PUBLIC
        /we4715
        /we4716
        /MP
        /utf-8
        /wd4828
    )
else()
    target_compile_options(PBRProject PRIVATE
        -Wall
        -Wextra
    )
endif()

# ============================================================
# 包含目录设置
# ============================================================

target_include_directories(PBRProject PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${PROJECT_HEADER_DIR}
    ${THIRDPARTY_LIB}

    "${THIRDPARTY_LIB}/glad/include"
    "${THIRDPARTY_LIB}/glfw-3.4/include"
    "${THIRDPARTY_LIB}/glm-0.9.8.5"
    "${THIRDPARTY_LIB}/glm-0.9.8.5/glm"
    "${THIRDPARTY_LIB}/GIT/assimp/include"
)

# ============================================================
# 第三方库链接
# ============================================================

target_link_libraries(PBRProject PUBLIC
    OpenGL32
)

target_link_libraries(PBRProject PRIVATE
    "${THIRDPARTY_LIB}/glfw-3.4/$<IF:$<CONFIG:Debug>,Debug,Release>/glfw3.lib"
    "${THIRDPARTY_LIB}/GIT/assimp/lib/$<IF:$<CONFIG:Debug>,Debug,Release>/assimp-vc143-mt$<$<CONFIG:Debug>:d>.lib"
    Freetype::Freetype
)

# ============================================================
# 统一输出目录设置
# ============================================================

set_target_properties(PBRProject PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY
        "${PROJECT_OUTPUT_DIR}/$<CONFIG>/PBRProject"

    ARCHIVE_OUTPUT_DIRECTORY
        "${PROJECT_OUTPUT_DIR}/$<CONFIG>/PBRProject"

    LIBRARY_OUTPUT_DIRECTORY
        "${PROJECT_OUTPUT_DIR}/$<CONFIG>/PBRProject"
)

# ============================================================
# 编译完成后自动复制资源
# ============================================================

add_custom_command(TARGET PBRProject POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/resources/"
        "${RESOURCE_DIR}"

    COMMENT "Copying resources to output directory..."
    VERBATIM
)

# ============================================================
# 编译完成后自动复制 Assimp DLL
#
# Debug         -> Debug DLL
# Release       -> Release DLL
# RelWithDebInfo-> Release DLL
# MinSizeRel    -> Release DLL
# ============================================================

add_custom_command(TARGET PBRProject POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${THIRDPARTY_LIB}/GIT/assimp/bin/$<IF:$<CONFIG:Debug>,Debug,Release>/"
        "$<TARGET_FILE_DIR:PBRProject>"

    COMMENT "Copying Assimp DLLs to output directory..."
    VERBATIM
)
