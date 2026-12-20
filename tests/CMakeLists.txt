# [0.0.1 T15] specs/features/0.0.1-shell.md
qt_add_executable(test_panel_order test_panel_order.cpp)
target_link_libraries(test_panel_order PRIVATE kgc_ui Qt6::Test)
add_test(NAME panel_order COMMAND test_panel_order)

# [0.0.1 T1] specs/features/0.0.1-shell.md
qt_add_executable(test_log_format test_log_format.cpp)
target_link_libraries(test_log_format PRIVATE kgc_app_log Qt6::Test)
add_test(NAME log_format COMMAND test_log_format)

# [0.0.2 T20 T21] specs/features/0.0.2-theme.md
qt_add_executable(test_settings_range test_settings_range.cpp)
target_link_libraries(test_settings_range PRIVATE kgc_app_settings Qt6::Test)
add_test(NAME settings_range COMMAND test_settings_range)
qt_add_executable(test_slot_model test_slot_model.cpp)
target_link_libraries(test_slot_model PRIVATE kgc_ui Qt6::Test)
add_test(NAME slot_model COMMAND test_slot_model)
qt_add_executable(test_theme_choice test_theme_choice.cpp)
target_link_libraries(test_theme_choice PRIVATE kgc_ui Qt6::Test)
add_test(NAME theme_choice COMMAND test_theme_choice)

# [0.0.3 T8] specs/features/0.0.3-windows.md
qt_add_executable(test_log_feed test_log_feed.cpp)
target_link_libraries(test_log_feed PRIVATE kgc_app_log Qt6::Test)
add_test(NAME log_feed COMMAND test_log_feed)
qt_add_executable(test_window_placement test_window_placement.cpp)
target_link_libraries(test_window_placement PRIVATE kgc_ui Qt6::Test)
add_test(NAME window_placement COMMAND test_window_placement)
qt_add_executable(test_cell_arrangement test_cell_arrangement.cpp)
target_link_libraries(test_cell_arrangement PRIVATE kgc_secondPanel Qt6::Test)
add_test(NAME cell_arrangement COMMAND test_cell_arrangement)

# [0.0.4 T2] specs/features/0.0.4-righttabs.md
qt_add_executable(test_right_tab_slot test_right_tab_slot.cpp)
target_compile_definitions(test_right_tab_slot PRIVATE KGC_TS_FILE="${PROJECT_SOURCE_DIR}/i18n/kgc_en.ts")
target_link_libraries(test_right_tab_slot PRIVATE kgc_ui Qt6::Test)
add_test(NAME right_tab_slot COMMAND test_right_tab_slot)

# [0.1.0 T1–T6] specs/features/0.1.0-link.md
qt_add_executable(test_mavlink_parser test_mavlink_parser.cpp)
target_link_libraries(test_mavlink_parser PRIVATE kgc_comm_mavlink Qt6::Test)
add_test(NAME mavlink_parser COMMAND test_mavlink_parser)
qt_add_executable(test_vehicle_updaters test_vehicle_updaters.cpp)
target_include_directories(test_vehicle_updaters PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/vehicle/states/internal")
target_link_libraries(test_vehicle_updaters PRIVATE kgc_vehicle_states Qt6::Test)
add_test(NAME vehicle_updaters COMMAND test_vehicle_updaters)
qt_add_executable(test_link_loss test_link_loss.cpp)
target_link_libraries(test_link_loss PRIVATE kgc_vehicle_states Qt6::Test)
add_test(NAME link_loss COMMAND test_link_loss)
qt_add_executable(test_firmware test_firmware.cpp)
target_link_libraries(test_firmware PRIVATE kgc_vehicle_firmware Qt6::Test)
add_test(NAME firmware COMMAND test_firmware)
qt_add_executable(test_vehicle_selection test_vehicle_selection.cpp)
target_link_libraries(test_vehicle_selection PRIVATE kgc_vehicle_registry Qt6::Test)
add_test(NAME vehicle_selection COMMAND test_vehicle_selection)

# [0.1.0 T7] specs/features/0.1.0-link.md
qt_add_executable(test_link_slots test_link_slots.cpp)
target_link_libraries(test_link_slots PRIVATE kgc_ui Qt6::Test)
add_test(NAME link_slots COMMAND test_link_slots)

# [0.1.1 T4 T5 T6] specs/features/0.1.1-link-hardening.md
qt_add_executable(test_udp_peers test_udp_peers.cpp)
target_include_directories(test_udp_peers PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/comm/links/internal")
target_link_libraries(test_udp_peers PRIVATE kgc_comm_links Qt6::Test)
add_test(NAME udp_peers COMMAND test_udp_peers)
qt_add_executable(test_serial_error test_serial_error.cpp)
target_include_directories(test_serial_error PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/comm/links/serial")
target_link_libraries(test_serial_error PRIVATE kgc_comm_links Qt6::Test)
add_test(NAME serial_error COMMAND test_serial_error)
qt_add_executable(test_no_vehicle test_no_vehicle.cpp)
target_link_libraries(test_no_vehicle PRIVATE kgc_link Qt6::Test)
add_test(NAME no_vehicle COMMAND test_no_vehicle)

# [0.2.0 T1–T12] specs/features/0.2.0-fcflash.md
qt_add_executable(test_bootloader_crc test_bootloader_crc.cpp)
target_link_libraries(test_bootloader_crc PRIVATE kgc_app_crc Qt6::Test)
add_test(NAME bootloader_crc COMMAND test_bootloader_crc)
qt_add_executable(test_job test_job.cpp)
target_link_libraries(test_job PRIVATE kgc_app_job Qt6::Test)
add_test(NAME job COMMAND test_job)
qt_add_executable(test_http test_http.cpp)
target_link_libraries(test_http PRIVATE kgc_app_net Qt6::Test)
add_test(NAME http COMMAND test_http)
qt_add_executable(test_port_registry test_port_registry.cpp)
target_link_libraries(test_port_registry PRIVATE kgc_comm_rawport Qt6::Test)
add_test(NAME port_registry COMMAND test_port_registry)
qt_add_executable(test_armed_policy test_armed_policy.cpp)
target_link_libraries(test_armed_policy PRIVATE kgc_vehicle_safety Qt6::Test)
add_test(NAME armed_policy COMMAND test_armed_policy)
qt_add_executable(test_command_queue test_command_queue.cpp)
target_link_libraries(test_command_queue PRIVATE kgc_vehicle_command Qt6::Test)
add_test(NAME command_queue COMMAND test_command_queue)
qt_add_executable(test_bootloader test_bootloader.cpp FakeBootStream.h)
target_include_directories(test_bootloader PRIVATE "${PROJECT_SOURCE_DIR}/src/features/fcFlash/internal")
target_link_libraries(test_bootloader PRIVATE kgc_fcFlash kgc_comm_rawport Qt6::Test)
add_test(NAME bootloader COMMAND test_bootloader)
qt_add_executable(test_firmware_image test_firmware_image.cpp)
target_include_directories(test_firmware_image PRIVATE "${PROJECT_SOURCE_DIR}/src/features/fcFlash/internal")
target_link_libraries(test_firmware_image PRIVATE kgc_fcFlash Qt6::Test)
add_test(NAME firmware_image COMMAND test_firmware_image)
qt_add_executable(test_ardupilot_manifest test_ardupilot_manifest.cpp)
target_include_directories(test_ardupilot_manifest PRIVATE "${PROJECT_SOURCE_DIR}/src/features/fcFlash/internal")
target_link_libraries(test_ardupilot_manifest PRIVATE kgc_fcFlash Qt6::Test)
target_compile_definitions(test_ardupilot_manifest PRIVATE KGC_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data/fcflash")
add_test(NAME ardupilot_manifest COMMAND test_ardupilot_manifest)
qt_add_executable(test_px4_releases test_px4_releases.cpp)
target_include_directories(test_px4_releases PRIVATE "${PROJECT_SOURCE_DIR}/src/features/fcFlash/internal")
target_link_libraries(test_px4_releases PRIVATE kgc_fcFlash Qt6::Test)
target_compile_definitions(test_px4_releases PRIVATE KGC_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data/fcflash")
add_test(NAME px4_releases COMMAND test_px4_releases)
qt_add_executable(test_autopilot_version test_autopilot_version.cpp)
target_include_directories(test_autopilot_version PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/vehicle/states/internal")
target_link_libraries(test_autopilot_version PRIVATE kgc_vehicle_states Qt6::Test)
add_test(NAME autopilot_version COMMAND test_autopilot_version)
qt_add_executable(test_pick_candidate test_pick_candidate.cpp)
target_include_directories(test_pick_candidate PRIVATE "${PROJECT_SOURCE_DIR}/src/features/fcFlash/internal")
target_link_libraries(test_pick_candidate PRIVATE kgc_fcFlash Qt6::Test)
add_test(NAME pick_candidate COMMAND test_pick_candidate)

# [0.3.0 T1–T8] specs/features/0.3.0-params.md
foreach(name T1_param_codec T2_param_value T3_param_file T4_param_metadata T5_param_gap T6_param_search)
    qt_add_executable(test_${name} test_${name}.cpp)
    target_include_directories(test_${name} PRIVATE "${PROJECT_SOURCE_DIR}/src/features/params/internal")
    target_link_libraries(test_${name} PRIVATE kgc_params kgc_comm_mavlink Qt6::Test)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()
qt_add_executable(test_T8_param_source test_T8_param_source.cpp)
target_link_libraries(test_T8_param_source PRIVATE kgc_vehicle_firmware Qt6::Test)
add_test(NAME T8_param_source COMMAND test_T8_param_source)

# [0.3.0 F5] specs/features/0.3.0-params.md
qt_add_executable(test_serial_eagain_keeps_link test_serial_eagain_keeps_link.cpp)
target_include_directories(test_serial_eagain_keeps_link PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/comm/links/serial")
target_link_libraries(test_serial_eagain_keeps_link PRIVATE kgc_comm_links Qt6::Test)
add_test(NAME serial_eagain_keeps_link COMMAND test_serial_eagain_keeps_link)

# [0.4.0 T1–T3] specs/features/0.4.0-sitl.md
foreach(name T1_sitl_files T2_sitl_arguments T3_sitl_home)
    qt_add_executable(test_${name} test_${name}.cpp)
    target_include_directories(test_${name} PRIVATE "${PROJECT_SOURCE_DIR}/src/features/sitl/internal")
    target_link_libraries(test_${name} PRIVATE kgc_sitl Qt6::Test)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()
target_compile_definitions(test_T3_sitl_home PRIVATE
    KGC_SITL_SETTINGS="${PROJECT_SOURCE_DIR}/src/features/sitl/internal/settings/sitl.settings.json")

# [0.4.1 T1–T5] specs/features/0.4.1-board-match.md
foreach(name T1_board_name_matches T2_board_preselect T3_manifest_other_boards T4_px4_other_boards)
    qt_add_executable(test_${name} test_${name}.cpp)
    target_include_directories(test_${name} PRIVATE "${PROJECT_SOURCE_DIR}/src/features/fcFlash/internal")
    target_link_libraries(test_${name} PRIVATE kgc_fcFlash Qt6::Test)
    target_compile_definitions(test_${name} PRIVATE KGC_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data/fcflash")
    add_test(NAME ${name} COMMAND test_${name})
endforeach()
qt_add_executable(test_T5_usb_name_sysfs test_T5_usb_name_sysfs.cpp)
target_include_directories(test_T5_usb_name_sysfs PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/comm/links/serial")
target_link_libraries(test_T5_usb_name_sysfs PRIVATE kgc_comm_links Qt6::Test)
add_test(NAME T5_usb_name_sysfs COMMAND test_T5_usb_name_sysfs)

# [0.4.2 T1–T6] specs/features/0.4.2-param-tree.md
qt_add_executable(test_T1_param_tree test_T1_param_tree.cpp)
target_include_directories(test_T1_param_tree PRIVATE "${PROJECT_SOURCE_DIR}/src/features/params/internal")
target_link_libraries(test_T1_param_tree PRIVATE kgc_params Qt6::Test)
target_compile_definitions(test_T1_param_tree PRIVATE KGC_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data/params")
add_test(NAME T1_param_tree COMMAND test_T1_param_tree)
qt_add_executable(test_T6_param_group_title test_T6_param_group_title.cpp)
target_link_libraries(test_T6_param_group_title PRIVATE kgc_vehicle_firmware Qt6::Test)
add_test(NAME T6_param_group_title COMMAND test_T6_param_group_title)

# [0.5.0 T7 T8 T10] specs/features/0.5.0-map.md
qt_add_executable(test_map_layer_slot test_map_layer_slot.cpp)
target_link_libraries(test_map_layer_slot PRIVATE kgc_ui Qt6::Test)
add_test(NAME map_layer_slot COMMAND test_map_layer_slot)
qt_add_executable(test_T8_tile_host test_T8_tile_host.cpp)
target_link_libraries(test_T8_tile_host PRIVATE kgc_app_boot Qt6::Test)
add_test(NAME T8_tile_host COMMAND test_T8_tile_host)
qt_add_executable(test_T10_blob_store test_T10_blob_store.cpp)
target_link_libraries(test_T10_blob_store PRIVATE kgc_app_store Qt6::Test)
add_test(NAME T10_blob_store COMMAND test_T10_blob_store)

# [0.7.0 T2] specs/features/0.7.0-mission-code.md
# [0.6.2 T1] specs/features/0.6.2-vehicle-motion.md
# [0.6.1 T1] specs/features/0.6.1-map-tilt.md
# [0.5.1 T1 T2] specs/features/0.5.1-map-sharp.md
# [0.5.0 T1 T2 T3 T4 T6] specs/features/0.5.0-map.md
foreach(test test_T1_tile_url test_T2_tile_math test_T3_scale_size test_T4_trail test_T6_download_plan test_T1_zoom_step test_T1_tilt_math test_T1_motion_math test_T2_projection)
    qt_add_executable(${test} ${test}.cpp)
    target_include_directories(${test} PRIVATE "${PROJECT_SOURCE_DIR}/src/features/map/internal")
    target_link_libraries(${test} PRIVATE kgc_map Qt6::Test)
    string(REGEX REPLACE "^test_" "" name "${test}")
    add_test(NAME ${name} COMMAND ${test})
endforeach()

# [0.6.0 T2 T3 T4 T5 T6 T7 T8 T10] specs/features/0.6.0-fly.md
qt_add_executable(test_T3_geo test_T3_geo.cpp)
target_link_libraries(test_T3_geo PRIVATE kgc_app_geo Qt6::Test)
add_test(NAME T3_geo COMMAND test_T3_geo)
qt_add_executable(test_T2_nav_updaters test_T2_nav_updaters.cpp)
target_include_directories(test_T2_nav_updaters PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/vehicle/states/internal")
target_link_libraries(test_T2_nav_updaters PRIVATE kgc_vehicle_states Qt6::Test)
add_test(NAME T2_nav_updaters COMMAND test_T2_nav_updaters)
foreach(name T4_flight_modes T5_vehicle_class T6_fly_steps T7_loiter_circle)
    qt_add_executable(test_${name} test_${name}.cpp)
    target_link_libraries(test_${name} PRIVATE kgc_vehicle_firmware Qt6::Test)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()
qt_add_executable(test_T8_guided_limits test_T8_guided_limits.cpp)
target_link_libraries(test_T8_guided_limits PRIVATE kgc_vehicle_safety Qt6::Test)
add_test(NAME T8_guided_limits COMMAND test_T8_guided_limits)
qt_add_executable(test_T10_topbar_hidden test_T10_topbar_hidden.cpp)
target_link_libraries(test_T10_topbar_hidden PRIVATE kgc_ui Qt6::Test)
add_test(NAME T10_topbar_hidden COMMAND test_T10_topbar_hidden)
# [0.6.0 T9] specs/features/0.6.0-fly.md
qt_add_executable(test_T9_fly_logic test_T9_fly_logic.cpp)
target_include_directories(test_T9_fly_logic PRIVATE "${PROJECT_SOURCE_DIR}/src/features/fly/internal")
target_link_libraries(test_T9_fly_logic PRIVATE kgc_fly Qt6::Test)
add_test(NAME T9_fly_logic COMMAND test_T9_fly_logic)

# [0.6.0 T11] specs/features/0.6.0-fly.md
qt_add_executable(test_T11_sitl_quadplane test_T11_sitl_quadplane.cpp)
target_include_directories(test_T11_sitl_quadplane PRIVATE "${PROJECT_SOURCE_DIR}/src/features/sitl/internal")
target_link_libraries(test_T11_sitl_quadplane PRIVATE kgc_sitl Qt6::Test)
add_test(NAME T11_sitl_quadplane COMMAND test_T11_sitl_quadplane)

# [0.7.0 T1–T13] specs/features/0.7.0-mission-code.md
qt_add_executable(test_units test_units.cpp)
target_link_libraries(test_units PRIVATE kgc_app_units Qt6::Test)
add_test(NAME units COMMAND test_units)
# [0.8.0 T22] specs/features/0.8.0-addon-code.md
foreach(name T1_step_runner T1_step_runner_more T1_step_packing T22_step_runner_yielding)
    qt_add_executable(test_${name} test_${name}.cpp StepRunnerRig.h)
    target_include_directories(test_${name} PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/vehicle/command/internal")
    target_link_libraries(test_${name} PRIVATE kgc_vehicle_command Qt6::Test)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()
foreach(name T3_mission_rules T3_mission_rules_items T3_mission_rules_values T3_mission_rules_states)
    qt_add_executable(test_${name} test_${name}.cpp test_T3_mission_rules.h)
    target_link_libraries(test_${name} PRIVATE kgc_vehicle_firmware Qt6::Test)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()
foreach(name T4_mission_rows T5_mission_places T5_mission_places_home T6_mission_edits T6_mission_edits_ends
        T6_mission_edits_checks T6_mission_edits_stats T6_mission_edits_history T7_plan_file T7_plan_file_errors T7_plan_file_writes
        T8_mission_codec T8_mission_codec_decode T8_mission_codec_same T9_mission_protocol T9_mission_protocol_links
        T10_mission_watch T11_mission_readiness T12_mission_overlay T12_mission_overlay_more T12_mission_overlay_hits
        T13_mission_text T13_mission_text_errors)
    qt_add_executable(test_${name} test_${name}.cpp test_T4_mission_rows.h)
    target_include_directories(test_${name} PRIVATE "${PROJECT_SOURCE_DIR}/src/features/mission/internal")
    target_link_libraries(test_${name} PRIVATE kgc_mission kgc_map kgc_vehicle_command kgc_vehicle_firmware Qt6::Positioning Qt6::Test)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()

# [0.8.0 T7 T8 T18] specs/features/0.8.0-addon-code.md
qt_add_executable(test_T7_message_codec test_T7_message_codec.cpp)
target_link_libraries(test_T7_message_codec PRIVATE kgc_comm_mavlink Qt6::Test)
add_test(NAME T7_message_codec COMMAND test_T7_message_codec)
qt_add_executable(test_T8_components test_T8_components.cpp)
target_include_directories(test_T8_components PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/vehicle/states/internal")
target_link_libraries(test_T8_components PRIVATE kgc_vehicle_states Qt6::Test)
add_test(NAME T8_components COMMAND test_T8_components)
qt_add_executable(test_T18_boot_plugins test_T18_boot_plugins.cpp)
target_link_libraries(test_T18_boot_plugins PRIVATE kgc_app_boot Qt6::Test)
add_test(NAME T18_boot_plugins COMMAND test_T18_boot_plugins)

# [0.8.0 T17] specs/features/0.8.0-addon-code.md
qt_add_executable(test_T17_runtime_panels test_T17_runtime_panels.cpp)
target_link_libraries(test_T17_runtime_panels PRIVATE kgc_ui Qt6::Test)
add_test(NAME T17_runtime_panels COMMAND test_T17_runtime_panels)

# [0.8.0 T11 T12 T13] specs/features/0.8.0-addon-code.md
# [0.8.0 T14] specs/features/0.8.0-addon-code.md
# [0.8.0 T9 T10 T25] specs/features/0.8.0-addon-code.md
# [0.8.0 T21] specs/features/0.8.0-addon-code.md
# [0.8.0 T19] specs/features/0.8.0-addon-code.md
# [0.8.0 T1 T2 T3 T4 T5 T6 T15 T16 T20] specs/features/0.8.0-addon-code.md
# [0.8.3 T86 T87] specs/features/0.8.3-addon-search.md
foreach(name T1_addon_manifest T2_addon_versions T3_addon_scan T4_addon_url_policy T5_watch_step T6_coalescer T15_addon_records T16_window_guards
        T19_vehicle_maps T20_addon_look T21_addon_texts T9_command_gate T10_raw_gate T25_mode_param_gates T14_addon_shapes
        T11_github_url T12_zip_rules T13_install_journal T13_install_journal_swap T86_plugin_index)
    qt_add_executable(test_${name} test_${name}.cpp)
    target_include_directories(test_${name} PRIVATE "${PROJECT_SOURCE_DIR}/src/features/addon/internal")
    target_link_libraries(test_${name} PRIVATE kgc_addon Qt6::Test)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()
target_compile_definitions(test_T3_addon_scan PRIVATE KGC_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/plugins"
    KGC_EXAMPLES="${PROJECT_SOURCE_DIR}/examples/plugins")
target_link_libraries(test_T4_addon_url_policy PRIVATE kgc_app_net)
target_link_libraries(test_T19_vehicle_maps PRIVATE kgc_vehicle_states kgc_vehicle_firmware)
target_link_libraries(test_T9_command_gate PRIVATE kgc_comm_mavlink)
target_link_libraries(test_T10_raw_gate PRIVATE kgc_comm_mavlink kgc_app_crc)
target_link_libraries(test_T25_mode_param_gates PRIVATE kgc_vehicle_command kgc_params)
target_link_libraries(test_T14_addon_shapes PRIVATE Qt6::Positioning)
target_link_libraries(test_T11_github_url PRIVATE kgc_app_net)
target_link_libraries(test_T12_zip_rules PRIVATE miniz_read)
target_compile_definitions(test_T12_zip_rules PRIVATE KGC_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data/addon/zips")
target_sources(test_T13_install_journal PRIVATE test_T13_install_journal.h)
target_sources(test_T13_install_journal_swap PRIVATE test_T13_install_journal.h)
# 벡터의 시각은 한국 시각(+09:00)이에요. 윈도의 MSVC CRT는 TZ를 "이름±시" 꼴로만 읽으므로 같은 시간대를 KST-9로 줘요.
if(WIN32)
    set(kgc_addon_test_tz "TZ=KST-9")
else()
    set(kgc_addon_test_tz "TZ=Asia/Seoul")
endif()
set_tests_properties(T6_coalescer T15_addon_records T20_addon_look PROPERTIES ENVIRONMENT "${kgc_addon_test_tz}")

# [0.8.0 T7 T23 T24] specs/features/0.8.0-addon-code.md
qt_add_executable(test_T7_message_codec_encode test_T7_message_codec_encode.cpp)
target_link_libraries(test_T7_message_codec_encode PRIVATE kgc_comm_mavlink Qt6::Test)
add_test(NAME T7_message_codec_encode COMMAND test_T7_message_codec_encode)
qt_add_executable(test_T23_param_single test_T23_param_single.cpp)
target_include_directories(test_T23_param_single PRIVATE "${PROJECT_SOURCE_DIR}/src/features/params/internal")
target_link_libraries(test_T23_param_single PRIVATE kgc_params kgc_comm_mavlink Qt6::Test)
add_test(NAME T23_param_single COMMAND test_T23_param_single)
qt_add_executable(test_T24_app_messages test_T24_app_messages.cpp)
target_link_libraries(test_T24_app_messages PRIVATE kgc_vehicle_states Qt6::Test)
add_test(NAME T24_app_messages COMMAND test_T24_app_messages)
