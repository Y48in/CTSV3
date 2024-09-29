set(lib_name "TA-Lib")

qt_add_library(${lib_name} INTERFACE)

if(WIN32)
    target_link_libraries(${lib_name}
        INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/lib/windows/multi-thread/ta_abstract_cmr.lib
        INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/lib/windows/multi-thread/ta_common_cmr.lib
        INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/lib/windows/multi-thread/ta_func_cmr.lib
        INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/lib/windows/multi-thread/ta_libc_cmr.lib
    )
elseif(UNIX)
    target_link_libraries(${lib_name}
        INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/lib/linux/multi-thread/libta_abstract_cmr.a
        INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/lib/linux/multi-thread/libta_common_cmr.a
        INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/lib/linux/multi-thread/libta_func_cmr.a
        INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/lib/linux/multi-thread/libta_libc_cmr.a
    )
endif()

target_include_directories(${lib_name}
    INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include
)
