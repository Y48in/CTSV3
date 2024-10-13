# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  "CMakeFiles/appCTS_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/appCTS_autogen.dir/ParseCache.txt"
  "Log/CMakeFiles/Log_autogen.dir/AutogenUsed.txt"
  "Log/CMakeFiles/Log_autogen.dir/ParseCache.txt"
  "Log/Log_autogen"
  "appCTS_autogen"
  )
endif()
