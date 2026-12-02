# [0.7.0 1.5] specs/features/0.7.0-mission-code.md
file(GLOB headers CONFIGURE_DEPENDS api/kgc/mission/*.h)
file(GLOB internal_sources CONFIGURE_DEPENDS internal/*.h internal/*.cpp)
qt_add_library(kgc_mission STATIC ${headers} ${internal_sources})
target_include_directories(kgc_mission PUBLIC api PRIVATE internal api/kgc/mission)
target_link_libraries(kgc_mission
    PUBLIC kgc_app_errors kgc_app_job kgc_ui kgc_vehicle_registry kgc_vehicle_firmware kgc_vehicle_safety Qt6::Positioning
    PRIVATE kgc_app_log kgc_app_geo kgc_app_units kgc_app_util kgc_app_paths kgc_app_scheduler kgc_app_constants
        kgc_comm_mavlink kgc_vehicle_command kgc_vehicle_outbound kgc_vehicle_states kgc_map kgc_params)
