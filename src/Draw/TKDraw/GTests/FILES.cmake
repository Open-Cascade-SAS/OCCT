# Test source files for TKDraw
set(OCCT_TKDraw_GTests_FILES_LOCATION "${CMAKE_CURRENT_LIST_DIR}")

if (WIN32)
  set(OCCT_TKDraw_GTests_FILES
    Draw_Window_Test.cxx
  )
endif()
