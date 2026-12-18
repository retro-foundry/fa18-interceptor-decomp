include(core_sources.cmake)
add_library(fa18_native_runtime OBJECT ${FA18_CORE_SOURCES} platform/pcm_output.c platform/file_io_host.c)
target_sources(fa18_native_runtime PRIVATE platform/host_input.c platform/window.c platform/pixel_scale.c)
target_sources(fa18_native_runtime PRIVATE render/presentation.c render/extended.c
    input/actions.c input/gamepad.c input/gamepad_config.c platform/sdl_gamepad.c)
target_sources(fa18_native_runtime PRIVATE platform/sdl_memory.c)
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
set(integer_assets ${CMAKE_CURRENT_BINARY_DIR}/generated/integer_tables.c)
add_custom_command(OUTPUT ${integer_assets}
    COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/scripts/gen_integer_tables.py ${integer_assets}
    DEPENDS ../scripts/gen_integer_tables.py VERBATIM)
add_library(fa18_integer_tables STATIC ${integer_assets})
set_property(TARGET fa18_integer_tables PROPERTY FOLDER "Core")
target_link_libraries(fa18_native_runtime PUBLIC fa18_integer_tables)
set(atmosphere_assets ${CMAKE_CURRENT_BINARY_DIR}/generated/atmosphere_assets.c)
add_custom_command(OUTPUT ${atmosphere_assets}
    COMMAND fa18_gen_atmosphere ${atmosphere_assets}
    DEPENDS fa18_gen_atmosphere ../tools/native/gen_atmosphere.c
    VERBATIM)
add_library(fa18_atmosphere STATIC render/atmosphere.c platform/aga_video.c ${atmosphere_assets})
target_link_libraries(fa18_atmosphere PUBLIC fa18_integer_tables)
target_include_directories(fa18_atmosphere PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
if(FA18_COMPACT_VIDEO)
    target_compile_definitions(fa18_atmosphere PUBLIC FA18_COMPACT_VIDEO)
endif()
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
    foreach(amiga_rate_target RTG040 RTG060 AGA040 AGA060 LEGACY_RTG)
        add_executable(fa18_native_amiga_rates_${amiga_rate_target}_test ../tools/native/native_amiga_rates_test.c)
        target_include_directories(fa18_native_amiga_rates_${amiga_rate_target}_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
        if(amiga_rate_target STREQUAL "LEGACY_RTG")
            target_compile_definitions(fa18_native_amiga_rates_${amiga_rate_target}_test PRIVATE FA18_TEST_LEGACY_RTG)
        else()
            target_compile_definitions(fa18_native_amiga_rates_${amiga_rate_target}_test PRIVATE FA18_AMIGA_${amiga_rate_target})
        endif()
        add_test(NAME fa18_native_amiga_rates_${amiga_rate_target} COMMAND fa18_native_amiga_rates_${amiga_rate_target}_test)
    endforeach()
    add_executable(fa18_native_menu_available_test ../tools/native/native_menu_available_test.c)
    target_link_libraries(fa18_native_menu_available_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_menu_available COMMAND fa18_native_menu_available_test)
    add_executable(fa18_native_amiga_clock_test ../tools/native/native_amiga_clock_test.c
        game/clock.c menu/menu_time_sample.c data/game_data.c)
    target_include_directories(fa18_native_amiga_clock_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(fa18_native_amiga_clock_test PRIVATE FA18_AMIGA FA18_NATIVE _CRT_SECURE_NO_WARNINGS)
    add_test(NAME fa18_native_amiga_clock COMMAND fa18_native_amiga_clock_test)
    add_executable(fa18_native_amiga_sort_test ../tools/native/native_amiga_sort_test.c)
    target_link_libraries(fa18_native_amiga_sort_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_amiga_sort COMMAND fa18_native_amiga_sort_test)
    add_executable(fa18_native_record_view_reset_test ../tools/native/native_record_view_reset_test.c)
    target_link_libraries(fa18_native_record_view_reset_test PRIVATE fa18_native_runtime)
    add_executable(fa18_native_region_dispatch_test ../tools/native/native_region_dispatch_test.c)
    target_link_libraries(fa18_native_region_dispatch_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_region_dispatch COMMAND fa18_native_region_dispatch_test)
    add_executable(fa18_native_voice_program_test ../tools/native/native_voice_program_test.c)
    target_link_libraries(fa18_native_voice_program_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_voice_program COMMAND fa18_native_voice_program_test)
    if(EXISTS ${PROJECT_SOURCE_DIR}/local/media/fa18.adf)
        add_test(NAME fa18_native_record_view_reset COMMAND fa18_native_record_view_reset_test
            ${PROJECT_SOURCE_DIR}/local/media/fa18.adf ${CMAKE_CURRENT_BINARY_DIR}/view-reset-pilot)
    endif()
    add_executable(fa18_native_demo_trace ../tools/native/native_demo_trace.c)
    target_link_libraries(fa18_native_demo_trace PRIVATE fa18_native_runtime)
    add_executable(fa18_native_mission_callbacks_test ../tools/native/native_mission_callbacks_test.c)
    target_link_libraries(fa18_native_mission_callbacks_test PRIVATE fa18_native_runtime)
    add_executable(fa18_native_mission_flight_check_test ../tools/native/native_mission_flight_check_test.c
        ../tools/native/mission_pilot.c ../tools/native/mission_observation.c)
    target_link_libraries(fa18_native_mission_flight_check_test PRIVATE fa18_native_runtime)
    add_executable(fa18_native_postflight_header_test ../tools/native/native_postflight_header_test.c)
    target_link_libraries(fa18_native_postflight_header_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_postflight_header COMMAND fa18_native_postflight_header_test)
    add_executable(fa18_native_diagnostic_image_test ../tools/native/native_diagnostic_image_test.c)
    target_link_libraries(fa18_native_diagnostic_image_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_diagnostic_image COMMAND fa18_native_diagnostic_image_test)
    add_executable(fa18_native_storage_range_test ../tools/native/native_storage_range_test.c)
    target_link_libraries(fa18_native_storage_range_test PRIVATE fa18_native_runtime)
    if(EMSCRIPTEN)
        target_link_options(fa18_native_storage_range_test PRIVATE -sENVIRONMENT=node -sINITIAL_MEMORY=67108864)
    endif()
    add_test(NAME fa18_native_storage_range COMMAND fa18_native_storage_range_test)
    add_executable(fa18_native_panel_copy_test ../tools/native/native_panel_copy_test.c)
    target_link_libraries(fa18_native_panel_copy_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_panel_copy COMMAND fa18_native_panel_copy_test)
    add_executable(fa18_native_enhanced_state_test ../tools/native/native_enhanced_state_test.c)
    target_link_libraries(fa18_native_enhanced_state_test PRIVATE fa18_native_runtime)
    add_executable(fa18_native_carrier_sub_test ../tools/native/native_carrier_sub_test.c)
    target_link_libraries(fa18_native_carrier_sub_test PRIVATE fa18_native_runtime)
    add_executable(fa18_native_model_clip_test ../tools/native/native_model_clip_test.c)
    target_link_libraries(fa18_native_model_clip_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_model_clip COMMAND fa18_native_model_clip_test)
    if(EXISTS ${PROJECT_SOURCE_DIR}/local/media/fa18.adf)
        add_test(NAME fa18_native_carrier_sub COMMAND fa18_native_carrier_sub_test
            ${PROJECT_SOURCE_DIR}/local/media/fa18.adf ${CMAKE_CURRENT_BINARY_DIR}/carrier-sub-pilot)
        foreach(rate 50 60)
            add_test(NAME fa18_native_enhanced_state_${rate} COMMAND fa18_native_enhanced_state_test
                ${PROJECT_SOURCE_DIR}/local/media/fa18.adf ${CMAKE_CURRENT_BINARY_DIR}/enhanced-state-${rate} ${rate})
        endforeach()
    endif()
    add_executable(fa18_native_sdl_gamepad_test ../tools/native/native_sdl_gamepad_test.c)
    target_link_libraries(fa18_native_sdl_gamepad_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_sdl_gamepad COMMAND fa18_native_sdl_gamepad_test)
    set_tests_properties(fa18_native_sdl_gamepad PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
    add_executable(fa18_native_gamepad_test ../tools/native/native_gamepad_test.c)
    target_link_libraries(fa18_native_gamepad_test PRIVATE fa18_native_runtime)
    if(EXISTS ${PROJECT_SOURCE_DIR}/local/media/fa18.adf)
        add_test(NAME fa18_native_gamepad COMMAND fa18_native_gamepad_test
            ${PROJECT_SOURCE_DIR}/local/media/fa18.adf ${CMAKE_CURRENT_BINARY_DIR}/controller-pilot)
    endif()
    add_executable(fa18_native_stall_rate_test ../tools/native/native_stall_rate_test.c)
    target_link_libraries(fa18_native_stall_rate_test PRIVATE fa18_native_runtime)
    if(EXISTS ${PROJECT_SOURCE_DIR}/local/media/fa18.adf)
        add_test(NAME fa18_native_stall_rate COMMAND fa18_native_stall_rate_test
            ${PROJECT_SOURCE_DIR}/local/media/fa18.adf ${CMAKE_CURRENT_BINARY_DIR}/stall-pilot)
    endif()
    add_executable(fa18_native_pixel_scale_test ../tools/native/native_pixel_scale_test.c)
    target_link_libraries(fa18_native_pixel_scale_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_pixel_scale COMMAND fa18_native_pixel_scale_test)
    set_tests_properties(fa18_native_pixel_scale PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
    add_executable(fa18_native_canvas_span_test ../tools/native/native_canvas_span_test.c)
    target_include_directories(fa18_native_canvas_span_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME fa18_native_canvas_spans COMMAND fa18_native_canvas_span_test)
    add_executable(fa18_native_atmosphere32_test ../tools/native/native_atmosphere32_test.c
        render/atmosphere.c platform/cooperative.c ${atmosphere_assets})
    target_compile_definitions(fa18_native_atmosphere32_test PRIVATE FA18_AMIGA FA18_COMPACT_VIDEO)
    target_include_directories(fa18_native_atmosphere32_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(fa18_native_atmosphere32_test PRIVATE fa18_integer_tables)
    add_test(NAME fa18_native_atmosphere32 COMMAND fa18_native_atmosphere32_test)
    add_executable(fa18_native_integer_test ../tools/native/native_integer_test.c)
    target_include_directories(fa18_native_integer_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(fa18_native_integer_test PRIVATE fa18_integer_tables)
    add_test(NAME fa18_native_integer COMMAND fa18_native_integer_test)
    add_executable(fa18_native_clock32_test ../tools/native/native_clock32_test.c
        ../tools/native/clock32_test_adapter.c)
    target_link_libraries(fa18_native_clock32_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_clock32 COMMAND fa18_native_clock32_test)
    add_executable(fa18_native_atmosphere_test ../tools/native/native_atmosphere_test.c)
    target_link_libraries(fa18_native_atmosphere_test PRIVATE fa18_atmosphere)
    set_property(TARGET fa18_native_atmosphere_test PROPERTY FOLDER "Tests")
    add_test(NAME fa18_native_atmosphere COMMAND fa18_native_atmosphere_test)
    add_executable(fa18_native_storage_test ../tools/native/native_storage_test.c)
    target_link_libraries(fa18_native_storage_test PRIVATE fa18_native_runtime)
    set_property(TARGET fa18_native_storage_test PROPERTY FOLDER "Tests")
    add_test(NAME fa18_native_storage COMMAND fa18_native_storage_test)
    add_executable(fa18_native_amiga_audio_buffers_test ../tools/native/native_amiga_audio_buffers_test.c)
    target_include_directories(fa18_native_amiga_audio_buffers_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME fa18_native_amiga_audio_buffers COMMAND fa18_native_amiga_audio_buffers_test)
endif()
add_executable(fa18_native main.c diagnostics/frame_delta.c)
if(NOT EMSCRIPTEN)
    add_executable(fa18_model_viewer model_viewer_main.c)
    target_link_libraries(fa18_model_viewer PRIVATE fa18_native_runtime)
    if(MSVC)
        target_compile_options(fa18_model_viewer PRIVATE /FI${CMAKE_CURRENT_SOURCE_DIR}/platform/runtime_memory.h /W4)
        set_property(TARGET fa18_model_viewer PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    else()
        target_compile_options(fa18_model_viewer PRIVATE -include ${CMAKE_CURRENT_SOURCE_DIR}/platform/runtime_memory.h -Wall -Wextra)
    endif()
endif()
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
target_link_libraries(fa18_native_runtime PUBLIC SDL3::SDL3-static)
if(NOT MSVC)
    target_link_libraries(fa18_native_runtime PUBLIC m)
endif()
target_link_libraries(fa18_native PRIVATE fa18_native_runtime)
if(MSVC)
    set_property(TARGET fa18_native PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
endif()
if(EMSCRIPTEN)
    configure_file(../web/retro-foundry.png retro-foundry.png COPYONLY)
    configure_file(../web/fa18-pcm-worklet.js fa18-pcm-worklet.js COPYONLY)
    foreach(asset gamepad-controls.svg flight-controls.js controller-overlay.js flightstick-controls.svg
                  hotas-controls.svg flightstick-controls.png hotas-controls.png)
        configure_file(../web/${asset} ${asset} COPYONLY)
    endforeach()
    target_sources(fa18_native_runtime PRIVATE platform/browser_pcm.c platform/browser_flightstick.c)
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
    add_executable(fa18_native_simulation_time_test ../tools/native/native_simulation_time_test.c flight/simulation_time.c)
    target_include_directories(fa18_native_simulation_time_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    if(NOT MSVC)
        target_link_libraries(fa18_native_simulation_time_test PRIVATE m)
    endif()
    add_test(NAME fa18_native_simulation_time COMMAND fa18_native_simulation_time_test)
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
    add_test(NAME fa18_native_artifact_policy
        COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/scripts/test_prune_build_artifacts.py)
    add_test(NAME fa18_native_artifact_cleanup
        COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/scripts/prune_build_artifacts.py --quiet)
    set_tests_properties(fa18_native_artifact_cleanup PROPERTIES FIXTURES_CLEANUP native_artifacts)
endif()
if(BUILD_TESTING AND EXISTS ${PROJECT_SOURCE_DIR}/local/media/fa18.adf)
    set(game_disk ${PROJECT_SOURCE_DIR}/local/media/fa18.adf)
    add_test(NAME fa18_native_enhanced_render_rates COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_enhanced_render_rates.py
        --runner $<TARGET_FILE:fa18_native> --output ${PROJECT_SOURCE_DIR}/build/enhanced-render-rates)
    add_test(NAME fa18_native_mission_callbacks COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_mission_callbacks.py
        --probe $<TARGET_FILE:fa18_native_mission_callbacks_test> --adf ${game_disk}
        --output ${PROJECT_SOURCE_DIR}/build/mission-callbacks)
    add_executable(fa18_native_audio_advance_test ../tools/native/native_audio_advance_test.c)
    target_link_libraries(fa18_native_audio_advance_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_audio_advance COMMAND fa18_native_audio_advance_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/audio-advance-$<CONFIG>)
    add_executable(fa18_native_missile_audio_test ../tools/native/native_missile_audio_test.c)
    target_link_libraries(fa18_native_missile_audio_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_missile_audio COMMAND fa18_native_missile_audio_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/missile-audio-$<CONFIG>)
    add_executable(fa18_native_effects_test ../tools/native/native_effects_test.c)
    target_link_libraries(fa18_native_effects_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_effects COMMAND fa18_native_effects_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/effects-$<CONFIG>)
    add_executable(fa18_native_audio_clock32_test ../tools/native/native_audio_advance_test.c
        ../tools/native/audio_clock32_test_adapter.c)
    target_compile_definitions(fa18_native_audio_clock32_test PRIVATE FA18_TEST_CLOCK32)
    target_link_libraries(fa18_native_audio_clock32_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_audio_clock32 COMMAND fa18_native_audio_clock32_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/audio-clock32-$<CONFIG>)
    if(NOT FA18_COMPACT_VIDEO AND NOT EMSCRIPTEN)
        add_executable(fa18_native_records_error ../tools/native/native_records_error.c)
        target_link_libraries(fa18_native_records_error PRIVATE fa18_native_runtime)
        set_property(TARGET fa18_native_records_error PROPERTY FOLDER "Tests")
        add_test(NAME fa18_native_missile_slew COMMAND ${Python3_EXECUTABLE}
            ${PROJECT_SOURCE_DIR}/tools/native/check_missile_slew.py
            --probe $<TARGET_FILE:fa18_native_records_error> --adf ${game_disk})
        add_test(NAME fa18_native_desktop_full_missions
            COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/native/check_desktop_mission_regression.py
                --runner $<TARGET_FILE:fa18_native>
                --out ${PROJECT_SOURCE_DIR}/build/desktop-full-mission-regression-$<CONFIG>)
        set_tests_properties(fa18_native_desktop_full_missions PROPERTIES
            LABELS "desktop;gameplay;missions" RUN_SERIAL TRUE TIMEOUT 1500)
    endif()
    if(FA18_COMPACT_VIDEO)
        add_executable(fa18_native_amiga_demo_test ../tools/native/native_amiga_demo_test.c)
        target_link_libraries(fa18_native_amiga_demo_test PRIVATE fa18_native_runtime)
        add_test(NAME fa18_native_amiga_demo COMMAND ${Python3_EXECUTABLE}
            ${PROJECT_SOURCE_DIR}/tools/native/check_amiga_demo.py
            --runner $<TARGET_FILE:fa18_native_amiga_demo_test>
            --adf ${game_disk} --output ${CMAKE_CURRENT_BINARY_DIR}/amiga-demo)
    endif()
    add_test(NAME fa18_native_gun_escort COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_desktop_mission_regression.py
        --runner $<TARGET_FILE:fa18_native>
        --fixtures ${PROJECT_SOURCE_DIR}/tools/native/fixtures/desktop-gun-escort-60
        --out ${PROJECT_SOURCE_DIR}/build/desktop-gun-escort-regression)
    foreach(component pcm_filter host_keys scene_exit record_expiry)
        set(component_sources ../tools/native/native_${component}_test.c)
        add_executable(fa18_native_${component}_test ${component_sources})
        target_link_libraries(fa18_native_${component}_test PRIVATE fa18_native_runtime)
    endforeach()
    # Countermeasure export is an original-oracle fixture with large RAM output;
    # retain its executable, while keeping default standalone checks bounded.
    add_test(NAME fa18_native_host_keys COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/run_component.py
        --test $<TARGET_FILE:fa18_native_host_keys_test>
        --out ${CMAKE_CURRENT_BINARY_DIR}/host-keys-$<CONFIG> --pilot-fixture region
        -- ${game_disk} @pilot @frame)
    foreach(check host_clock native_audio_trace frame_times flight_start menu fixed_timing demo_start flight_cadence cli_modes)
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
