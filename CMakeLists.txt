# CMakeList.txt: 顶层 CMake 项目文件，在此处执行全局配置
# 并包含子项目。
#
cmake_minimum_required(VERSION 3.10)
set (CMAKE_CXX_FLAGS_RELWITHDEBINFO "-Od -Zi -DNDEBUG")

set(PROJECT_OUTPUT_DIR CACHE PATH "PBRProject output directory")
if(PROJECT_OUTPUT_DIR STREQUAL "")
	message(FATAL_ERROR "Invalid PBRProject output directory")
endif()
set(THIRDPARTY_LIB CACHE PATH "thirdparty directory")
if(THIRDPARTY_LIB STREQUAL "")
	message(FATAL_ERROR "Invalid thirdparty dir")
endif()
set(PROJECT_HEADER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/Include/" CACHE PATH "PBRProject header file directory")
message(STATUS "header dir =${PROJECT_HEADER_DIR}")

###按目录结构生成filter的宏
macro(source_group_by_dir source_files)
    if(MSVC)
        set(sgbd_cur_dir ${CMAKE_CURRENT_SOURCE_DIR})
        foreach(sgbd_file ${source_files})
		    set(GROUP "")
		    get_filename_component(PARENT_DIR "${sgbd_file}" DIRECTORY "${sgbd_cur_dir}")
			if(PARENT_DIR)
               string(REPLACE "/" "\\" GROUP ${PARENT_DIR})
			endif()
            if ("${sgbd_file}" MATCHES ".*\\.cpp")
               set(GROUP "Source Files\\${GROUP}")
            elseif("${sgbd_file}" MATCHES ".*\\.c")
                set(GROUP "Source Files\\${GROUP}")
            elseif("${sgbd_file}" MATCHES ".*\\.h")
                set(GROUP "Header Files\\${GROUP}")
            endif()
            source_group("${GROUP}" FILES "${sgbd_file}")
        endforeach(sgbd_file)
    endif(MSVC)
endmacro(source_group_by_dir)

# 如果支持，请为 MSVC 编译器启用热重载。
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("PBRProject")

# 包含子项目。
add_subdirectory ("src")

#方便浏览cmakelist等各种其它文件
file(GLOB_RECURSE CMake_ReadMe_Files CMakeLists.txt "cmake/*.*")
list(APPEND CMake_ReadMe_Files "${CMAKE_BINARY_DIR}/CMakeCache.txt" "README.md" ".clang-format")
source_group(TREE "${CMAKE_CURRENT_LIST_DIR}" FILES ${CMake_ReadMe_Files})
add_custom_target(PBRProject_CMakeFiles_ReadMe SOURCES ${CMake_ReadMe_Files})
set_property(TARGET PBRProject_CMakeFiles_ReadMe PROPERTY FOLDER "Misc")

if(TARGET PBRProject)
  set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT PBRProject)
endif()
