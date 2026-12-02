# [0.7.0 1.5 6.13] specs/features/0.7.0-mission-code.md
# [0.7.0 6.16] specs/features/0.7.0-mission-code.md
# [0.7.0 1.5 S4] specs/features/0.7.0-mission-code.md
# [0.7.0 1.5] specs/features/0.7.0-mission-code.md
file(GLOB headers CONFIGURE_DEPENDS api/kgc/mission/*.h)
file(GLOB internal_sources CONFIGURE_DEPENDS internal/*.h internal/*.cpp)
set(ui_sources ui/MissionOverlay.h ui/MissionOverlay.cpp ui/MissionRowModel.h ui/MissionRowModel.cpp ui/MissionMarkModel.h
    ui/MissionMarkModel.cpp ui/MissionEditController.h ui/MissionEditController.cpp ui/MissionController.h ui/MissionController.cpp
    ui/register.cpp)
set(qml_files ui/MissionLayer.qml ui/MissionToolsLayer.qml ui/MissionTab.qml ui/MissionRow.qml ui/MissionFields.qml
    ui/MissionNumber.qml ui/MissionCombo.qml ui/MissionKind.qml ui/MissionSelect.qml ui/MissionDialogs.qml
    ui/MissionStart.qml ui/MissionProgress.qml ui/MissionHoldButton.qml)
foreach(file IN LISTS qml_files)
    get_filename_component(name "${file}" NAME)
    set_source_files_properties("${file}" PROPERTIES QT_RESOURCE_ALIAS "${name}")
endforeach()
# DEPENDENCIES QtPositioning이 있어야 qmllint가 MissionOverlay·MissionEditController의 QGeoCoordinate 형을 찾아요.
qt_add_qml_module(kgc_mission STATIC URI Kgc.Mission
    OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Kgc/Mission"
    QML_FILES ${qml_files}
    SOURCES ${headers} ${internal_sources} ${ui_sources}
    DEPENDENCIES QtPositioning)
target_include_directories(kgc_mission PUBLIC api PRIVATE internal ui api/kgc/mission)
target_link_libraries(kgc_mission
    PUBLIC kgc_app_errors kgc_app_job kgc_ui kgc_vehicle_registry kgc_vehicle_firmware kgc_vehicle_safety Qt6::Positioning
    PRIVATE kgc_app_log kgc_app_geo kgc_app_units kgc_app_util kgc_app_paths kgc_app_scheduler kgc_app_constants
        kgc_comm_mavlink kgc_vehicle_command kgc_vehicle_outbound kgc_vehicle_states kgc_map kgc_params)
