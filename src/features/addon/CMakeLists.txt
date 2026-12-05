# [0.8.0 1.5 8.1] specs/features/0.8.0-addon-code.md
# [0.8.0 1.5 2.14 5.6] specs/features/0.8.0-addon-code.md
# [0.8.0 8.1 8.4 8.10] specs/features/0.8.0-addon-code.md
# [0.8.0 1.5] specs/features/0.8.0-addon-code.md
file(GLOB headers CONFIGURE_DEPENDS api/kgc/addon/*.h)
file(GLOB logic CONFIGURE_DEPENDS internal/*.h internal/*.cpp ui/surface/*.h ui/surface/*.cpp)
set(internal_qml ui/AddonRow.qml ui/AddonDetails.qml ui/AddonPageHeader.qml ui/AddonPageEmpty.qml ui/AddonToastLayer.qml ui/AddonShapesLayer.qml)
# 별칭 없이 qrc:/qt/qml/Kgc/Addon/ui/ 아래에 그대로 둬요(셸이 주소로 만들어요).
set_source_files_properties(${internal_qml} PROPERTIES QT_QML_INTERNAL_TYPE TRUE)
qt_add_qml_module(kgc_addon STATIC URI Kgc.Addon OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml/Kgc/Addon"
    QML_FILES ui/AddonSettingsSection.qml ${internal_qml}
    SOURCES ${headers} ${logic} ui/AddonController.h ui/AddonController.cpp ui/AddonListModel.h ui/AddonListModel.cpp
        ui/AddonUiLink.h ui/AddonUiLink.cpp ui/ProblemModel.h ui/ProblemModel.cpp ui/register.cpp
    DEPENDENCIES QtQuick QtLocation)
# Qt가 거절하는 qmldir예요: 플러그인이 앱 모듈이나 막은 Qt 모듈을 import하면 이것으로 바꿔 줘요.
qt_add_resources(kgc_addon "addon_blocked" PREFIX "/kgc-addon/blocked" BASE internal/blocked FILES internal/blocked/qmldir)
target_include_directories(kgc_addon PUBLIC api PRIVATE internal ui ui/surface api/kgc/addon)
target_link_libraries(kgc_addon
    PUBLIC kgc_app_errors kgc_ui kgc_vehicle_registry kgc_vehicle_safety Qt6::Qml Qt6::Quick
    PRIVATE kgc_app_log kgc_app_paths kgc_app_scheduler kgc_app_i18n kgc_app_job kgc_app_net kgc_app_util kgc_app_constants
        kgc_comm_mavlink kgc_vehicle_command kgc_vehicle_outbound kgc_vehicle_states kgc_vehicle_firmware kgc_params)
target_link_libraries(kgc_addon PRIVATE Qt6::Svg)
# 문제·복사 글의 앱 판은 플러그인이 바꿀 수 있는 applicationVersion() 대신 빌드의 판을 써요.
target_compile_definitions(kgc_addon PRIVATE KGC_VERSION="${PROJECT_VERSION}")
# Shapes.h의 QGeoCoordinate는 Qt Positioning, RawGate.cpp의 RTCM3 CRC-24Q(crc24q)는 app/crc에만 있어요.
target_link_libraries(kgc_addon PRIVATE Qt6::Positioning kgc_app_crc)
