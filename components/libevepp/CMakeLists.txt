FILE(GLOB_RECURSE app_sources ${COMPONENT_DIR}/src/*.*)

idf_component_register(
    INCLUDE_DIRS "inc"
    SRCS ${app_sources}
    REQUIRES driver)

target_compile_options(${COMPONENT_LIB} PRIVATE -DIPS_50 -DFT81X_ENABLE -DEVE_4_INTERNAL_OSC -DEVE_4 -DLINUX_PLATFORM -DBUFFER_OPTIMIZATION)
