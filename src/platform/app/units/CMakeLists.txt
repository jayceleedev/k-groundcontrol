# [0.7.0 1.2 2.1] specs/features/0.7.0-mission-code.md
file(GLOB_RECURSE sources CONFIGURE_DEPENDS api/*.h internal/*.h internal/*.cpp)
add_library(kgc_app_units STATIC ${sources})
target_include_directories(kgc_app_units PUBLIC api PRIVATE internal)
target_link_libraries(kgc_app_units PUBLIC kgc_app_errors Qt6::Core)
