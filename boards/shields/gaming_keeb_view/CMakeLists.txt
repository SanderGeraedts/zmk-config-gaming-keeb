if(CONFIG_ZMK_DISPLAY AND CONFIG_GAMING_KEEB_VIEW)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(status_screen.c hints.c stats.c draw.c)
endif()
