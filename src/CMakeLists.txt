add_library(fa18_native_runtime OBJECT diagnostics/replay.c diagnostics/frame_capture.c diagnostics/flight_trace.c diagnostics/audio_trace.c menu/files.c menu/postflight_file_callers.c
    game/frontend.c game/storage.c menu/menu.c flight/flight.c flight/records.c game/setup.c
    render/raster.c world/scene.c render/model.c render/model_state.c render/display.c cockpit/cockpit_assets.c
    audio/audio_assets.c audio/mixer.c audio/sound_resources.c menu/menu_start.c render/viewport.c
    input/input_display_setup.c render/render_page.c
    cockpit/frame_tail.c cockpit/hud_stream.c
    cockpit/frame_labels.c cockpit/flight_markers.c
    cockpit/frame_markers.c flight/control_effects.c
    flight/record_control_actions.c render/corner_view.c
    cockpit/stores.c cockpit/hud_stores.c
    input/input.c input/pending_input.c input/input_events.c
    input/command_dispatch.c input/view_commands.c input/player_input.c
    game/clock.c game/main_loop_timers.c
    input/control_actions.c game/update_sequence.c game/context_publication.c
    world/scene_placements.c render/draw_stream.c render/active_planes.c
    render/projection.c render/projection_readouts.c render/circle.c
    world/followup_placements.c world/grid_projection_packet.c
    render/model_strips.c render/vertex_tail.c render/history_projection.c
    cockpit/cockpit_script.c render/faces.c
    input/flight_commands.c
    cockpit/hud.c cockpit/postflight_hud.c cockpit/hud_readouts.c
    cockpit/hud_marks.c cockpit/view_marks.c
    cockpit/hud_bars.c render/render_span.c
    cockpit/postflight_variants.c cockpit/message_line.c
    game/notify.c
    render/display_records.c render/render_polygon.c render/render_line.c
    render/render_buffers.c render/plot.c render/clip.c
    render/polygon_clip.c flight/attitude.c game/stages.c
    math/matrix_route.c menu/postflight_completion.c menu/postflight_messages.c world/map_detail_component_route.c
    world/map_detail_fields.c world/map_detail_gate.c world/map_packet.c
    world/map_packet_column_table.c world/map_packet_control_stream.c world/map_packet_control_walker.c
    world/map_packet_coordinate_setup.c world/map_packet_depth_stage.c world/map_packet_directory.c
    world/map_packet_low_filter.c world/map_packet_original_pass.c world/map_packet_pass_runner.c
    world/map_packet_pass_selector.c world/map_packet_record_stage.c world/map_packet_relative_offset.c
    world/map_packet_selector.c world/map_packet_stage.c world/map_packet_static_data.c
    world/map_packet_transform.c world/map_packet_wide_control_stream.c
    game/main_loop_control_messages.c cockpit/text.c menu/menu_setup.c
    game/message_reset.c menu/menu_available.c menu/menu_table.c menu/menu_transition.c
    input/command_selection.c input/indexed_commands.c cockpit/numbers.c
    world/scene_dispatch.c world/scene_setup.c flight/control_records.c
    math/matrix.c math/fixed_math.c flight/tracking.c render/view.c
    game/stage_tables.c game/fault.c menu/menu_cold.c
    game/context_refresh.c world/template_placements.c
    world/placement_order.c render/renderer_workspace.c audio/sound.c render/view_transform.c game/messages.c
    game/post_input_tick.c game/post_input.c world/scene_bootstrap.c world/template_gates.c
    input/input_device_callbacks.c menu/menu_return.c menu/menu_followup.c menu/menu_outcome.c
    game/update_stage.c flight/record_update_stage.c flight/flight_record_actions.c
    flight/flight_dynamics.c flight/flight_recorder.c flight/record_steering.c
    flight/record_matrix_update.c flight/indexed_record_update.c menu/postflight_scheduler.c
    flight/candidate_record_update.c flight/candidate_record_scan.c
    flight/candidate_level_walk.c
    flight/flight_geometry.c input/control_input.c render/plane_tests.c
    flight/flight_motion_helpers.c flight/record_region_probe.c
    game/selector_origin.c
    flight/main_loop_flight_controls.c
    input/command_publication.c input/context_commands.c cockpit/cockpit.c
    menu/menu_context_finish.c flight/target_heading.c
    assets/disk.c assets/hunk.c assets/media.c assets/sha256.c
    assets/ilbm.c platform/pcm_output.c platform/host_compat.c platform/guest_memory.c)
target_sources(fa18_native_runtime PRIVATE platform/host_input.c platform/host_keys.c platform/window.c)
target_sources(fa18_native_runtime PRIVATE platform/sdl_memory.c)
target_sources(fa18_native_runtime PRIVATE platform/runtime_memory.c)
target_sources(fa18_native_runtime PRIVATE render/presentation.c)
target_sources(fa18_native_runtime PRIVATE render/widescreen.c)
target_sources(fa18_native_runtime PRIVATE render/extended.c)
target_sources(fa18_native_runtime PRIVATE cockpit/panel_extension.c)
target_sources(fa18_native_runtime PRIVATE render/terrain.c)
target_sources(fa18_native_runtime PRIVATE render/canvas.c)
add_executable(fa18_gen_atmosphere ../tools/native/gen_atmosphere.c)
target_include_directories(fa18_gen_atmosphere PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(fa18_gen_atmosphere PRIVATE _CRT_SECURE_NO_WARNINGS)
set_property(TARGET fa18_gen_atmosphere PROPERTY FOLDER "Tools")
if(EMSCRIPTEN)
    # This build-time generator writes to the host checkout through Node.
    target_link_options(fa18_gen_atmosphere PRIVATE -sNODERAWFS=1 -sENVIRONMENT=node -sSTACK_SIZE=1048576)
endif()
if(NOT MSVC)
    target_link_libraries(fa18_gen_atmosphere PRIVATE m)
endif()
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/generated)
set(atmosphere_assets ${CMAKE_CURRENT_BINARY_DIR}/generated/atmosphere_assets.c)
add_custom_command(OUTPUT ${atmosphere_assets}
    COMMAND fa18_gen_atmosphere ${atmosphere_assets}
    DEPENDS fa18_gen_atmosphere ../tools/native/gen_atmosphere.c
    VERBATIM)
add_library(fa18_atmosphere STATIC render/atmosphere.c platform/aga_video.c ${atmosphere_assets})
target_include_directories(fa18_atmosphere PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
set_property(TARGET fa18_atmosphere PROPERTY FOLDER "Core")
target_link_libraries(fa18_native_runtime PUBLIC fa18_atmosphere)
add_executable(fa18_preview_atmosphere ../tools/native/preview_atmosphere.c)
target_compile_definitions(fa18_preview_atmosphere PRIVATE _CRT_SECURE_NO_WARNINGS)
target_link_libraries(fa18_preview_atmosphere PRIVATE fa18_atmosphere)
if(NOT MSVC)
    target_link_libraries(fa18_preview_atmosphere PRIVATE m)
endif()
set_property(TARGET fa18_preview_atmosphere PROPERTY FOLDER "Tools")
if(BUILD_TESTING)
    add_executable(fa18_native_atmosphere_test ../tools/native/native_atmosphere_test.c)
    target_link_libraries(fa18_native_atmosphere_test PRIVATE fa18_atmosphere)
    set_property(TARGET fa18_native_atmosphere_test PROPERTY FOLDER "Tests")
    add_test(NAME fa18_native_atmosphere COMMAND fa18_native_atmosphere_test)
endif()
add_executable(fa18_native main.c diagnostics/frame_delta.c)
# audio/mixer.c:filter uses ordered float operations, including its double denormal
# offset. Avoid fused contraction or fast-math rewriting in the native mixer.
if(MSVC)
    set_source_files_properties(audio/mixer.c PROPERTIES COMPILE_OPTIONS "/fp:strict")
else()
    set_source_files_properties(audio/mixer.c PROPERTIES COMPILE_OPTIONS "-ffp-contract=off;-fno-fast-math")
endif()
foreach(native_target fa18_native_runtime fa18_native)
    if(MSVC)
        target_compile_options(${native_target} PRIVATE /FI${CMAKE_CURRENT_SOURCE_DIR}/platform/runtime_memory.h)
    else()
        target_compile_options(${native_target} PRIVATE -include ${CMAKE_CURRENT_SOURCE_DIR}/platform/runtime_memory.h)
    endif()
endforeach()
target_include_directories(fa18_native_runtime PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(fa18_native_runtime PUBLIC FA18_NATIVE SDL_MAIN_HANDLED _CRT_SECURE_NO_WARNINGS)
target_link_libraries(fa18_native_runtime PUBLIC SDL2-static)
target_link_libraries(fa18_native PRIVATE fa18_native_runtime)
if(EMSCRIPTEN)
    configure_file(../web/retro-foundry.png retro-foundry.png COPYONLY)
    target_sources(fa18_native PRIVATE platform/browser.c)
    target_link_options(fa18_native PRIVATE
        -sASYNCIFY=1 -sASYNCIFY_STACK_SIZE=1048576
        -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=67108864
        -sSTACK_SIZE=8388608 -sFORCE_FILESYSTEM=1
        -sENVIRONMENT=web -sEXIT_RUNTIME=1
        "-sEXPORTED_RUNTIME_METHODS=['FS','callMain']"
        "--shell-file=${CMAKE_CURRENT_SOURCE_DIR}/../web/shell.html")
    set_target_properties(fa18_native PROPERTIES OUTPUT_NAME fa18 SUFFIX ".html")
    set_property(TARGET fa18_native APPEND PROPERTY LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../web/shell.html)
endif()
add_custom_command(TARGET fa18_native POST_BUILD
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../scripts/prune_build_artifacts.py --quiet
    COMMENT "Bound disposable replay and validation artifacts")
if(MSVC)
    target_compile_options(fa18_native_runtime PRIVATE /W4 /Gy)
    target_compile_options(fa18_native PRIVATE /W4 /Gy)
    target_link_options(fa18_native PRIVATE /OPT:REF "/MAP:${CMAKE_CURRENT_BINARY_DIR}/fa18_native.map")
else()
    target_compile_options(fa18_native_runtime PRIVATE -Wall -Wextra -ffunction-sections -fdata-sections)
    target_compile_options(fa18_native PRIVATE -Wall -Wextra -ffunction-sections -fdata-sections)
    target_link_options(fa18_native PRIVATE -Wl,--gc-sections "-Wl,-Map,${CMAKE_CURRENT_BINARY_DIR}/fa18_native.map")
endif()

if(BUILD_TESTING)
    add_executable(fa18_native_fullscreen_test ../tools/native/native_fullscreen_test.c)
    target_link_libraries(fa18_native_fullscreen_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_fullscreen COMMAND fa18_native_fullscreen_test)
    set_tests_properties(fa18_native_fullscreen PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
    add_executable(fa18_frame_pacer_test ../tools/amiga/frame_pacer_test.c)
    target_include_directories(fa18_frame_pacer_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME fa18_host_frame_pacing COMMAND fa18_frame_pacer_test)
    add_executable(fa18_native_fixed_step_test ../tools/native/native_fixed_step_test.c)
    target_include_directories(fa18_native_fixed_step_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME fa18_native_fixed_step COMMAND fa18_native_fixed_step_test)
    add_executable(fa18_native_flight_cadence_test ../tools/native/native_flight_cadence_test.c)
    target_include_directories(fa18_native_flight_cadence_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME fa18_native_flight_cadence_schedule COMMAND fa18_native_flight_cadence_test)
    # Clock and fixed-storage checks require no copyrighted game disk.
    foreach(component clock preallocation)
        add_executable(fa18_native_${component}_test ../tools/native/native_${component}_test.c)
        target_link_libraries(fa18_native_${component}_test PRIVATE fa18_native_runtime)
    endforeach()
    add_test(NAME fa18_native_clock_precision COMMAND fa18_native_clock_test)
    add_test(NAME fa18_native_preallocation COMMAND fa18_native_preallocation_test)
    set_tests_properties(fa18_native_preallocation PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy")
    add_executable(fa18_native_widescreen_geometry_test ../tools/native/native_widescreen_geometry_test.c)
    target_link_libraries(fa18_native_widescreen_geometry_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_widescreen_geometry COMMAND fa18_native_widescreen_geometry_test)
    set_tests_properties(fa18_native_widescreen_geometry PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
    add_test(NAME fa18_native_artifact_policy
        COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/scripts/test_prune_build_artifacts.py)
    add_test(NAME fa18_native_artifact_cleanup
        COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/scripts/prune_build_artifacts.py --quiet)
    set_tests_properties(fa18_native_artifact_cleanup PROPERTIES FIXTURES_CLEANUP native_artifacts)
endif()
if(BUILD_TESTING AND EXISTS ${PROJECT_SOURCE_DIR}/local/media/fa18.adf)
    set(game_disk ${PROJECT_SOURCE_DIR}/local/media/fa18.adf)
    add_executable(fa18_native_atmosphere_scene_test ../tools/native/native_atmosphere_scene_test.c)
    foreach(atmosphere_config IN LISTS CMAKE_CONFIGURATION_TYPES CMAKE_BUILD_TYPE)
        file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/atmosphere-scene-${atmosphere_config})
    endforeach()
    target_link_libraries(fa18_native_atmosphere_scene_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_atmosphere_scene COMMAND fa18_native_atmosphere_scene_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/atmosphere-scene-$<CONFIG>)
    add_test(NAME fa18_native_overhead_fog COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_overhead_fog.py --runner $<TARGET_FILE:fa18_native>)
    add_executable(fa18_native_presentation_messages_test ../tools/native/native_presentation_messages_test.c)
    target_link_libraries(fa18_native_presentation_messages_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_presentation_messages COMMAND fa18_native_presentation_messages_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/presentation-messages-$<CONFIG>)
    add_executable(fa18_native_cockpit_outline_test ../tools/native/native_cockpit_outline_test.c)
    target_link_libraries(fa18_native_cockpit_outline_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_cockpit_outline COMMAND fa18_native_cockpit_outline_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/cockpit-outline-$<CONFIG>)
    add_executable(fa18_native_presentation_spawn_test ../tools/native/native_presentation_spawn_test.c)
    target_link_libraries(fa18_native_presentation_spawn_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_presentation_spawn COMMAND fa18_native_presentation_spawn_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/presentation-spawn-$<CONFIG>)
    add_executable(fa18_native_presentation_temporal_test ../tools/native/native_presentation_temporal_test.c)
    target_link_libraries(fa18_native_presentation_temporal_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_presentation_temporal COMMAND fa18_native_presentation_temporal_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/presentation-temporal-$<CONFIG>)
    add_executable(fa18_native_presentation_location_test ../tools/native/native_presentation_location_test.c)
    target_link_libraries(fa18_native_presentation_location_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_presentation_location COMMAND fa18_native_presentation_location_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/presentation-location-$<CONFIG>)
    add_executable(fa18_native_building_visibility_test ../tools/native/native_building_visibility_test.c)
    target_link_libraries(fa18_native_building_visibility_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_building_visibility COMMAND fa18_native_building_visibility_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/building-visibility-$<CONFIG>)
    add_executable(fa18_native_widescreen_seams_test ../tools/native/native_widescreen_seams_test.c)
    target_link_libraries(fa18_native_widescreen_seams_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_widescreen_seams COMMAND fa18_native_widescreen_seams_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/widescreen-seams-$<CONFIG>)
    foreach(component pcm_filter postflight_schedule qualification_sequence
                      mission_success campaign_session recorded_patrol_input pcm_buffer
                      music_transition mode_two countermeasures host_keys scene_exit record_expiry presentation)
        set(component_sources ../tools/native/native_${component}_test.c)
        if(component STREQUAL "mission_success" OR component STREQUAL "campaign_session")
            list(APPEND component_sources ../tools/native/mission_pilot.c)
        endif()
        if(component STREQUAL "mode_two")
            list(APPEND component_sources ../tools/native/gun_discovery.c)
        endif()
        add_executable(fa18_native_${component}_test ${component_sources})
        target_link_libraries(fa18_native_${component}_test PRIVATE fa18_native_runtime)
    endforeach()
    add_test(NAME fa18_native_presentation COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/presentation-pilot-$<CONFIG>)
    add_test(NAME fa18_native_widescreen COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/widescreen-pilot-$<CONFIG> 1 --wide)
    add_test(NAME fa18_native_canvas COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/canvas-pilot-$<CONFIG> 1 --canvas)
    add_test(NAME fa18_native_presentation_demo COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/presentation-demo-pilot-$<CONFIG> 1 --demo)
    add_test(NAME fa18_native_camera_transitions COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/camera-transitions-pilot-$<CONFIG> 1 --transitions)
    add_test(NAME fa18_native_cadence_camera_transitions COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/cadence-camera-pilot-$<CONFIG> 1 --transitions --cadence)
    add_test(NAME fa18_native_widescreen_demo COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/widescreen-demo-pilot-$<CONFIG> 1 --demo --wide)
    add_test(NAME fa18_native_widescreen_artifacts COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/widescreen-artifacts-pilot-$<CONFIG> 1 --artifacts)
    add_test(NAME fa18_native_widescreen_cockpit COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/widescreen-cockpit-pilot-$<CONFIG> 1 --cockpit --cadence)
    add_test(NAME fa18_native_widescreen_cockpit_demo COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/widescreen-cockpit-demo-pilot-$<CONFIG> 1 --cockpit --cadence --demo)
    add_test(NAME fa18_native_vertical_cockpit COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/vertical-cockpit-pilot-$<CONFIG> 1 --vertical --cadence)
    add_test(NAME fa18_native_vertical_demo COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/vertical-demo-pilot-$<CONFIG> 1 --vertical --cadence --demo)
    add_test(NAME fa18_native_vertical_artifacts COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/vertical-artifacts-pilot-$<CONFIG> 1 --artifacts --vertical)
    add_test(NAME fa18_native_presentation_missions COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_presentation_missions.py
        --test $<TARGET_FILE:fa18_native_presentation_test>)
    add_test(NAME fa18_native_widescreen_missions COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_presentation_missions.py
        --test $<TARGET_FILE:fa18_native_presentation_test> --wide)
    add_test(NAME fa18_native_canvas_missions COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_presentation_missions.py
        --test $<TARGET_FILE:fa18_native_presentation_test> --canvas)
    add_test(NAME fa18_native_widescreen_parity COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_widescreen.py --runner $<TARGET_FILE:fa18_native>)
    add_test(NAME fa18_native_pcm_buffers COMMAND fa18_native_pcm_buffer_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/pcm-buffer-pilot-$<CONFIG>)
    foreach(digit 1 2 5 7)
        add_test(NAME fa18_native_music_transition_${digit} COMMAND fa18_native_music_transition_test
            ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/music-${digit}-pilot-$<CONFIG> ${digit})
    endforeach()
    # Countermeasure export is an original-oracle fixture with large RAM output;
    # retain its executable, while keeping default standalone checks bounded.
    add_test(NAME fa18_native_host_keys COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/run_component.py
        --test $<TARGET_FILE:fa18_native_host_keys_test>
        --out ${CMAKE_CURRENT_BINARY_DIR}/host-keys-$<CONFIG>
        -- ${game_disk} @pilot @frame)
    foreach(mode 3 4 5 6 7 8)
        add_test(NAME fa18_native_mode_${mode} COMMAND ${Python3_EXECUTABLE}
            ${PROJECT_SOURCE_DIR}/tools/native/run_component.py
            --test $<TARGET_FILE:fa18_native_mode_two_test>
            --out ${CMAKE_CURRENT_BINARY_DIR}/mode-${mode}-$<CONFIG>
            -- ${game_disk} @pilot @frame ${mode})
    endforeach()
    foreach(check host_clock native_audio_trace frame_times flight_start menu fixed_timing demo_start flight_cadence)
        set(check_arguments)
        if(check STREQUAL "host_clock")
            list(APPEND check_arguments --out ${CMAKE_CURRENT_BINARY_DIR}/host-clock-$<CONFIG>)
        endif()
        string(REPLACE "native_audio_trace" "audio_trace" check_name "${check}")
        add_test(NAME fa18_native_${check_name} COMMAND ${Python3_EXECUTABLE}
            ${PROJECT_SOURCE_DIR}/tools/native/check_${check}.py --runner $<TARGET_FILE:fa18_native>
            ${check_arguments})
    endforeach()
    add_test(NAME fa18_native_frontend COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_frontend.py --runner $<TARGET_FILE:fa18_native>
        --map ${CMAKE_CURRENT_BINARY_DIR}/fa18_native.map)
    add_test(NAME fa18_native_preallocation_output COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_preallocation.py --runner $<TARGET_FILE:fa18_native>
        --reference ${PROJECT_SOURCE_DIR}/tools/native/fixtures/native-output-baseline.json
        --out ${CMAKE_CURRENT_BINARY_DIR}/preallocation-output-$<CONFIG>)
    add_test(NAME fa18_native_audio_rate COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_native_audio_rate.py --runner $<TARGET_FILE:fa18_native>
        --out ${CMAKE_CURRENT_BINARY_DIR}/audio-rate-$<CONFIG>)
    add_test(NAME fa18_native_new_pilot_tour COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_new_pilot_tour.py --runner $<TARGET_FILE:fa18_native>
        --out ${CMAKE_CURRENT_BINARY_DIR}/new-pilot-tour-$<CONFIG>)
    set_tests_properties(fa18_native_new_pilot_tour PROPERTIES LABELS campaign RUN_SERIAL TRUE)
    if(EXISTS ${PROJECT_SOURCE_DIR}/captures/native/demo01/input.fa18in)
        add_test(NAME fa18_native_scene_exit COMMAND ${Python3_EXECUTABLE}
            ${PROJECT_SOURCE_DIR}/tools/native/run_component.py
            --test $<TARGET_FILE:fa18_native_scene_exit_test>
            --out ${CMAKE_CURRENT_BINARY_DIR}/scene-exit-$<CONFIG>
            -- ${game_disk} ${PROJECT_SOURCE_DIR}/captures/native/demo01/input.fa18in @pilot @frame)
        add_test(NAME fa18_native_record_expiry COMMAND fa18_native_record_expiry_test
            ${game_disk} ${PROJECT_SOURCE_DIR}/captures/native/demo01/input.fa18in
            ${CMAKE_CURRENT_BINARY_DIR}/record-expiry-save-$<CONFIG>)
    endif()
    if(EXISTS ${PROJECT_SOURCE_DIR}/captures/native/qual_fail_crashes/input.fa18in)
        add_test(NAME fa18_native_replay COMMAND ${Python3_EXECUTABLE}
            ${PROJECT_SOURCE_DIR}/tools/native/check_replay.py --runner $<TARGET_FILE:fa18_native>)
        add_test(NAME fa18_native_event_replay COMMAND ${Python3_EXECUTABLE}
            ${PROJECT_SOURCE_DIR}/tools/native/test_native_replay_anchors.py --runner $<TARGET_FILE:fa18_native>)
    endif()
endif()
if(BUILD_TESTING)
    get_property(native_tests DIRECTORY PROPERTY TESTS)
    list(REMOVE_ITEM native_tests fa18_native_artifact_cleanup)
    set_tests_properties(${native_tests} PROPERTIES WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
        FIXTURES_REQUIRED native_artifacts)
endif()

# Automatically group new checks too; the game and runtime stay at the top.
get_property(native_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
foreach(native_target IN LISTS native_targets)
    if(native_target MATCHES "_test$")
        set_target_properties(${native_target} PROPERTIES FOLDER "Tests")
    endif()
endforeach()
