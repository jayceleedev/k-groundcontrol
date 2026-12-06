# [0.8.0 1.2 1.9] specs/features/0.8.0-addon-code.md
# [0.8.0 1.2] specs/features/0.8.0-addon-code.md
# [0.7.0 1.2] specs/features/0.7.0-mission-code.md
# [0.6.2 5.10] specs/features/0.6.2-vehicle-motion.md
# [0.6.1 5.15] specs/features/0.6.1-map-tilt.md
# [0.6.0 5.1 5.13] specs/features/0.6.0-fly.md
# [0.5.1 5.10] specs/features/0.5.1-map-sharp.md
# [0.5.0 S1 S7 S11] specs/features/0.5.0-map.md
# [0.4.1 6.4] specs/features/0.4.1-board-match.md
# [0.4.0 5.4] specs/features/0.4.0-sitl.md
# [0.3.0 5.5 6.8-1] specs/features/0.3.0-params.md
# [0.2.0 T1–T12] specs/features/0.2.0-fcflash.md
# [0.1.1 T7] specs/features/0.1.1-link-hardening.md
# [0.1.0 T1–T6] specs/features/0.1.0-link.md
# [0.0.4 T41 T42 T43] specs/features/0.0.4-righttabs.md
# [0.0.4 T1] specs/features/0.0.4-righttabs.md
# [0.0.3 T1 T14] specs/features/0.0.3-windows.md
# [0.0.1 T1] specs/features/0.0.1-shell.md
cmake_minimum_required(VERSION 3.28)
project(KGroundControl VERSION 0.8.1 LANGUAGES CXX C
    HOMEPAGE_URL "https://github.com/jayceleedev/k-groundcontrol")
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
find_package(Qt6 6.12 REQUIRED COMPONENTS Core Network SerialPort Gui Qml Quick QuickControls2 LinguistTools Test QuickTest QuickEffects Graphs Svg Sql Positioning Location)
qt_standard_project_setup(REQUIRES 6.5)
# 부품과 테마 하위 폴더도 같은 QML 모듈을 찾도록 qmldir를 만들어요.
qt_policy(SET QTP0004 NEW)
include(CTest)
set(KGC_EXTRA_TESTS_DIR "" CACHE PATH "외부 시험 폴더")
include(cmake/gen/SettingsGen.cmake)
include(cmake/CPM.cmake)
include(cmake/icons/Icons.cmake)
foreach(module app/errors app/log app/paths app/boot app/settings app/i18n app/constants app/scheduler app/crc app/job app/net app/store app/geo app/units app/util
    comm/mavlink comm/rawport comm/links
    vehicle/firmware vehicle/states vehicle/outbound vehicle/command vehicle/registry vehicle/safety ui)
    add_subdirectory(src/platform/${module})
endforeach()
foreach(module shell link reference appSettings uiGallery analyze secondPanel vehicleInfo logs preflight fcFlash sitl map fly mission addon params)
    add_subdirectory(src/features/${module})
endforeach()
add_subdirectory(src/main)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
if(KGC_EXTRA_TESTS_DIR)
    add_subdirectory("${KGC_EXTRA_TESTS_DIR}" extra_tests)
endif()
