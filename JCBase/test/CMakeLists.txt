# 自动扫描 test_*.c，放进去就会编
file(GLOB JCBASE_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/test_*.c"
)

# 测试产物统一放 test/result/<配置>/
set(JCBASE_TEST_OUTPUT_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/result/$<CONFIG>")

foreach(_src IN LISTS JCBASE_TEST_SOURCES)
    get_filename_component(_name "${_src}" NAME_WE)

    add_executable(${_name} "${_src}")
    target_link_libraries(${_name} PRIVATE jcbase)

    set_target_properties(${_name} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${JCBASE_TEST_OUTPUT_DIR}"
        PDB_OUTPUT_DIRECTORY     "${JCBASE_TEST_OUTPUT_DIR}"
    )

    if(JCBASE_MSVC_LIKE)
        target_compile_options(${_name} PRIVATE /W4 /utf-8)
        target_compile_definitions(${_name} PRIVATE _CRT_SECURE_NO_WARNINGS)
    else()
        target_compile_options(${_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    # 动态库时把 jcbase.dll 复制到测试 exe 旁边，运行时能找到
    if(WIN32 AND JCBASE_BUILD_SHARED)
        add_custom_command(TARGET ${_name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy
                    $<TARGET_FILE:jcbase>
                    "${JCBASE_TEST_OUTPUT_DIR}/"
            COMMENT "copy jcbase.dll -> ${_name}")
    endif()

    add_test(NAME ${_name} COMMAND ${_name})
endforeach()
