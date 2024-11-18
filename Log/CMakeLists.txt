set(lib_name "Log")

qt_add_library(${lib_name} STATIC
    logger.h logger.cpp
)

target_link_libraries(${lib_name}
    PRIVATE Qt::Quick
)
target_include_directories(${lib_name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
