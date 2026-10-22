include(core_sources.cmake)
add_library(fa18_native_runtime OBJECT ${FA18_CORE_SOURCES} platform/pcm_output.c platform/file_io_host.c)
target_sources(fa18_native_runtime PRIVATE platform/host_input.c platform/window.c platform/pixel_scale.c)
target_sources(fa18_native_runtime PRIVATE input/actions.c input/gamepad.c input/gamepad_config.c platform/sdl_gamepad.c)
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
    add_executable(fa18_native_gamepad_test ../tools/native/native_gamepad_test.c)
    target_link_libraries(fa18_native_gamepad_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_gamepad COMMAND fa18_native_gamepad_test
        ${PROJECT_SOURCE_DIR}/local/media/fa18.adf ${CMAKE_CURRENT_BINARY_DIR}/gamepad-pilot-$<CONFIG>)
    add_executable(fa18_native_sdl_gamepad_test ../tools/native/native_sdl_gamepad_test.c)
    target_link_libraries(fa18_native_sdl_gamepad_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_sdl_gamepad COMMAND fa18_native_sdl_gamepad_test)
    set_tests_properties(fa18_native_sdl_gamepad PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
    add_executable(fa18_native_pixel_scale_test ../tools/native/native_pixel_scale_test.c)
    target_link_libraries(fa18_native_pixel_scale_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_pixel_scale COMMAND fa18_native_pixel_scale_test)
    set_tests_properties(fa18_native_pixel_scale PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
    foreach(canvas_mode reference amiga32)
        add_executable(fa18_native_canvas_${canvas_mode}_test ../tools/native/native_canvas_math_test.c
            render/canvas.c render/terrain.c render/atmosphere.c platform/cooperative.c ${atmosphere_assets})
        target_compile_definitions(fa18_native_canvas_${canvas_mode}_test PRIVATE FA18_NATIVE FA18_COMPACT_VIDEO)
        # The probe owns its actual renderer implementation; the linked host
        # runtime supplies ordinary storage access, not duplicate raster APIs.
        foreach(api canvas_bind canvas_current canvas_input canvas_terrain_input canvas_polygon
                    canvas_project canvas_segment canvas_line canvas_plot canvas_circle
                    atmosphere_isqrt atmosphere_metres atmosphere_density atmosphere_fog
                    atmosphere_fog_q12 atmosphere_fog_colour atmosphere_model_colour
                    atmosphere_palette atmosphere_view atmosphere_sky atmosphere_primitive
                    atmosphere_world_primitive cooperative_service cooperative_set
                    cooperative_set_geometry_stable cooperative_geometry_stable cooperative_nonrendering cooperative_set_nonrendering
                    terrain_background terrain_polygon terrain_seed_tile)
            target_compile_definitions(fa18_native_canvas_${canvas_mode}_test PRIVATE
                native_${api}=native_${api}_raster_probe)
        endforeach()
        if(canvas_mode STREQUAL "amiga32")
            target_compile_definitions(fa18_native_canvas_${canvas_mode}_test PRIVATE FA18_AMIGA)
        endif()
        target_link_libraries(fa18_native_canvas_${canvas_mode}_test PRIVATE fa18_native_runtime)
    endforeach()
    add_test(NAME fa18_native_canvas_math COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_canvas_math.py
        --reference $<TARGET_FILE:fa18_native_canvas_reference_test>
        --amiga $<TARGET_FILE:fa18_native_canvas_amiga32_test>)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
        add_executable(fa18_native_canvas_geometry_test ../tools/native/native_canvas_geometry_test.c
            render/canvas.c render/material_phase.c platform/cooperative.c)
        target_compile_definitions(fa18_native_canvas_geometry_test PRIVATE
            FA18_NATIVE FA18_AMIGA FA18_COMPACT_VIDEO FA18_AMIGA_RTG040)
        foreach(api canvas_bind canvas_current canvas_input canvas_terrain_input canvas_terrain_input_prepared
                    canvas_polygon canvas_project canvas_segment canvas_line canvas_plot canvas_circle
                    cooperative_service cooperative_set cooperative_set_geometry_stable cooperative_geometry_stable cooperative_nonrendering cooperative_set_nonrendering)
            target_compile_definitions(fa18_native_canvas_geometry_test PRIVATE native_${api}=native_${api}_geometry_probe)
        endforeach()
        target_link_libraries(fa18_native_canvas_geometry_test PRIVATE fa18_native_runtime)
        add_test(NAME fa18_native_canvas_geometry COMMAND fa18_native_canvas_geometry_test)
        foreach(record_mode current reference)
            add_library(fa18_record_${record_mode}_probe OBJECT ../tools/native/native_record_transform_adapter.c)
            target_include_directories(fa18_record_${record_mode}_probe PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
            target_compile_definitions(fa18_record_${record_mode}_probe PRIVATE
                FA18_NATIVE FA18_AMIGA FA18_COMPACT_VIDEO
                native_record_test_vertices=native_record_${record_mode}_vertices)
            foreach(api model_prepare_ground_bounds model_draw scene_placement)
                target_compile_definitions(fa18_record_${record_mode}_probe PRIVATE
                    native_${api}=native_${api}_record_${record_mode}_probe)
            endforeach()
            target_compile_options(fa18_record_${record_mode}_probe PRIVATE -fwrapv)
            if(record_mode STREQUAL "current")
                target_compile_definitions(fa18_record_${record_mode}_probe PRIVATE FA18_AMIGA_RTG040)
            endif()
        endforeach()
        add_executable(fa18_native_record_transform_test ../tools/native/native_record_transform_test.c)
        target_link_libraries(fa18_native_record_transform_test PRIVATE
            fa18_record_current_probe fa18_record_reference_probe fa18_native_runtime)
        add_test(NAME fa18_native_record_transform COMMAND fa18_native_record_transform_test)
        foreach(clip_mode current reference)
            add_library(fa18_clip_${clip_mode}_probe OBJECT ../tools/native/native_clip_preparation_adapter.c)
            target_include_directories(fa18_clip_${clip_mode}_probe PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
            target_compile_definitions(fa18_clip_${clip_mode}_probe PRIVATE
                FA18_NATIVE FA18_AMIGA FA18_COMPACT_VIDEO
                clip_and_draw_polygon_retained=native_clip_${clip_mode}_draw_retained
                draw_polygon=native_clip_fixture_draw_polygon)
            foreach(api clip_stage clip_crossing clip_and_draw_polygon)
                target_compile_definitions(fa18_clip_${clip_mode}_probe PRIVATE
                    ${api}=${api}_${clip_mode}_probe)
            endforeach()
            target_compile_options(fa18_clip_${clip_mode}_probe PRIVATE -fwrapv)
            if(clip_mode STREQUAL "current")
                target_compile_definitions(fa18_clip_${clip_mode}_probe PRIVATE FA18_AMIGA_RTG040)
            endif()
        endforeach()
        add_executable(fa18_native_clip_preparation_test ../tools/native/native_clip_preparation_test.c)
        target_link_libraries(fa18_native_clip_preparation_test PRIVATE
            fa18_clip_current_probe fa18_clip_reference_probe fa18_native_runtime)
        add_test(NAME fa18_native_clip_preparation COMMAND fa18_native_clip_preparation_test)
        foreach(grid_frame_mode current reference)
            add_library(fa18_grid_frame_${grid_frame_mode}_probe OBJECT world/grid_projection_packet.c)
            target_include_directories(fa18_grid_frame_${grid_frame_mode}_probe PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
            target_compile_definitions(fa18_grid_frame_${grid_frame_mode}_probe PRIVATE
                FA18_NATIVE FA18_AMIGA FA18_COMPACT_VIDEO
                draw_grid_projection_packet=native_grid_frame_${grid_frame_mode})
            target_compile_options(fa18_grid_frame_${grid_frame_mode}_probe PRIVATE -fwrapv)
            if(grid_frame_mode STREQUAL "current")
                target_compile_definitions(fa18_grid_frame_${grid_frame_mode}_probe PRIVATE FA18_AMIGA_RTG040)
            endif()
        endforeach()
        add_executable(fa18_native_grid_frame_test ../tools/native/native_grid_frame_test.c)
        target_link_libraries(fa18_native_grid_frame_test PRIVATE
            fa18_grid_frame_current_probe fa18_grid_frame_reference_probe fa18_native_runtime)
        add_test(NAME fa18_native_grid_frame COMMAND fa18_native_grid_frame_test)
    endif()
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
if(EMSCRIPTEN)
    configure_file(../web/retro-foundry.png retro-foundry.png COPYONLY)
    configure_file(../web/fa18-pcm-worklet.js fa18-pcm-worklet.js COPYONLY)
    configure_file(../web/gamepad-controls.svg gamepad-controls.svg COPYONLY)
    configure_file(../web/flight-controls.js flight-controls.js COPYONLY)
    configure_file(../web/controller-overlay.js controller-overlay.js COPYONLY)
    configure_file(../web/flightstick-controls.svg flightstick-controls.svg COPYONLY)
    configure_file(../web/hotas-controls.svg hotas-controls.svg COPYONLY)
    configure_file(../web/flightstick-controls.png flightstick-controls.png COPYONLY)
    configure_file(../web/hotas-controls.png hotas-controls.png COPYONLY)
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
    add_executable(fa18_native_damage_speed_test ../tools/native/native_damage_speed_test.c)
    target_link_libraries(fa18_native_damage_speed_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_damage_speed COMMAND fa18_native_damage_speed_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/damage-speed-$<CONFIG>)
    set_tests_properties(fa18_native_damage_speed PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy")
    add_executable(fa18_native_audio_advance_test ../tools/native/native_audio_advance_test.c)
    target_link_libraries(fa18_native_audio_advance_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_audio_advance COMMAND fa18_native_audio_advance_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/audio-advance-$<CONFIG>)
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
        add_executable(fa18_native_matrix_error ../tools/native/native_matrix_error.c)
        target_link_libraries(fa18_native_matrix_error PRIVATE fa18_native_runtime)
        set_property(TARGET fa18_native_matrix_error PROPERTY FOLDER "Tests")
        add_executable(fa18_native_demo_trace ../tools/native/native_demo_trace.c)
        target_link_libraries(fa18_native_demo_trace PRIVATE fa18_native_runtime)
        set_property(TARGET fa18_native_demo_trace PROPERTY FOLDER "Tests")
        add_executable(fa18_native_demo_corrections_test ../tools/native/native_demo_corrections_test.c)
        target_link_libraries(fa18_native_demo_corrections_test PRIVATE fa18_native_runtime)
        add_test(NAME fa18_native_demo_corrections COMMAND fa18_native_demo_corrections_test
            ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/demo-corrections-$<CONFIG>)
        add_test(NAME fa18_native_demo_gameplay
            COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/native/check_demo_gameplay.py
                --runner $<TARGET_FILE:fa18_native_demo_trace>
                --desktop $<TARGET_FILE:fa18_native>
                --adf ${game_disk}
                --output ${PROJECT_SOURCE_DIR}/build/desktop-demo-gameplay)
        set_tests_properties(fa18_native_demo_gameplay PROPERTIES
            LABELS "desktop;gameplay" RUN_SERIAL TRUE TIMEOUT 240)
        add_test(NAME fa18_native_assisted_demo_gameplay
            COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/native/check_assisted_demo.py
                --runner $<TARGET_FILE:fa18_native_demo_trace> --desktop $<TARGET_FILE:fa18_native>
                --adf ${game_disk} --output ${PROJECT_SOURCE_DIR}/build/desktop-assisted-demo)
        set_tests_properties(fa18_native_assisted_demo_gameplay PROPERTIES
            LABELS "desktop;gameplay;assisted-demo" RUN_SERIAL TRUE TIMEOUT 240)
        add_test(NAME fa18_native_desktop_full_missions
            COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/native/check_desktop_mission_regression.py
                --runner $<TARGET_FILE:fa18_native>
                --out ${PROJECT_SOURCE_DIR}/build/desktop-full-mission-regression-$<CONFIG>)
        set_tests_properties(fa18_native_desktop_full_missions PROPERTIES
            LABELS "desktop;gameplay;missions" RUN_SERIAL TRUE TIMEOUT 1500)
    endif()
    add_executable(fa18_native_simulation_flight_test ../tools/native/native_simulation_flight_test.c)
    target_link_libraries(fa18_native_simulation_flight_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_stall_pitch COMMAND fa18_native_simulation_flight_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/stall-pitch-$<CONFIG> stall)
    add_test(NAME fa18_native_simulation_flight COMMAND fa18_native_simulation_flight_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/simulation-flight-$<CONFIG>)
    add_test(NAME fa18_native_simulation_flight_30 COMMAND fa18_native_simulation_flight_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/simulation-flight30-$<CONFIG> 30)
    add_test(NAME fa18_native_simulation_flight_25 COMMAND fa18_native_simulation_flight_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/simulation-flight25-$<CONFIG> 25)
    if(FA18_COMPACT_VIDEO)
        add_executable(fa18_native_demo_restart_test ../tools/native/native_demo_restart_test.c)
        target_link_libraries(fa18_native_demo_restart_test PRIVATE fa18_native_runtime)
        add_test(NAME fa18_native_demo_restart COMMAND fa18_native_demo_restart_test
            ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/demo-restart)
        add_executable(fa18_native_amiga_demo_test ../tools/native/native_amiga_demo_test.c)
        target_link_libraries(fa18_native_amiga_demo_test PRIVATE fa18_native_runtime)
        add_test(NAME fa18_native_amiga_demo COMMAND fa18_native_amiga_demo_test
            ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/amiga-demo)
        add_executable(fa18_native_simulation_service_test ../tools/native/native_simulation_service_test.c)
        target_link_libraries(fa18_native_simulation_service_test PRIVATE fa18_native_runtime)
        if(NOT MSVC)
            target_link_libraries(fa18_native_simulation_service_test PRIVATE m)
        endif()
        add_test(NAME fa18_native_simulation_services COMMAND fa18_native_simulation_service_test
            ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/simulation-services)
        add_executable(fa18_native_storage_owner_test ../tools/native/native_storage_owner_test.c)
        target_link_libraries(fa18_native_storage_owner_test PRIVATE fa18_native_runtime)
        add_test(NAME fa18_native_storage_owners COMMAND fa18_native_storage_owner_test)
        add_test(NAME fa18_native_storage_guards COMMAND ${Python3_EXECUTABLE}
            ${PROJECT_SOURCE_DIR}/tools/native/check_storage_guards.py
            --executable $<TARGET_FILE:fa18_native_storage_owner_test>)
        add_executable(fa18_native_chunky_span_test ../tools/native/native_chunky_span_test.c)
        target_link_libraries(fa18_native_chunky_span_test PRIVATE fa18_native_runtime)
        add_test(NAME fa18_native_chunky_span COMMAND fa18_native_chunky_span_test ${game_disk})
        add_executable(fa18_native_raster_cpu_test ../tools/native/native_raster_cpu_test.c)
        target_link_libraries(fa18_native_raster_cpu_test PRIVATE fa18_native_runtime)
        add_test(NAME fa18_native_raster_cpu COMMAND fa18_native_raster_cpu_test)
        add_executable(fa18_native_chunky_points_test ../tools/native/native_chunky_points_test.c)
        target_link_libraries(fa18_native_chunky_points_test PRIVATE fa18_native_runtime)
        add_test(NAME fa18_native_chunky_points COMMAND fa18_native_chunky_points_test)
        add_executable(fa18_native_clip_stage_test ../tools/native/native_clip_stage_test.c)
        target_link_libraries(fa18_native_clip_stage_test PRIVATE fa18_native_runtime)
        add_test(NAME fa18_native_clip_stage COMMAND fa18_native_clip_stage_test)
        add_executable(fa18_native_chunky_test ../tools/native/native_chunky_test.c)
        target_link_libraries(fa18_native_chunky_test PRIVATE fa18_native_runtime)
        add_test(NAME fa18_native_chunky COMMAND fa18_native_chunky_test
            ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/chunky-$<CONFIG>)
        add_executable(fa18_native_simulation_game_test ../tools/native/native_simulation_game_test.c)
        target_link_libraries(fa18_native_simulation_game_test PRIVATE fa18_native_runtime)
        if(NOT MSVC)
            target_link_libraries(fa18_native_simulation_game_test PRIVATE m)
        endif()
        add_test(NAME fa18_native_simulation_game COMMAND fa18_native_simulation_game_test
            ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/simulation-$<CONFIG>)
    endif()
    add_executable(fa18_native_bitmap_atmosphere_test ../tools/native/native_bitmap_atmosphere_test.c)
    target_link_libraries(fa18_native_bitmap_atmosphere_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_bitmap_atmosphere COMMAND fa18_native_bitmap_atmosphere_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/bitmap-atmosphere-$<CONFIG>)
    add_executable(fa18_native_atmosphere_fade_test ../tools/native/native_atmosphere_fade_test.c)
    target_link_libraries(fa18_native_atmosphere_fade_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_atmosphere_fade COMMAND fa18_native_atmosphere_fade_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/atmosphere-fade-$<CONFIG>)
    add_executable(fa18_native_demo_entry_test ../tools/native/native_demo_entry_test.c)
    target_link_libraries(fa18_native_demo_entry_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_demo_entry COMMAND fa18_native_demo_entry_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/demo-entry-$<CONFIG>)
    add_executable(fa18_native_free_flight_input_test ../tools/native/native_free_flight_input_test.c)
    target_link_libraries(fa18_native_free_flight_input_test PRIVATE fa18_native_runtime)
    foreach(aircraft 1 2)
        foreach(rate 50 60)
            add_test(NAME fa18_native_free_flight_secret_${aircraft}_${rate} COMMAND fa18_native_free_flight_input_test
                ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/free-flight-secret-${aircraft}-${rate}-$<CONFIG> 0 ${aircraft} ${rate})
        endforeach()
    endforeach()
    foreach(location 1 2 3 4)
        add_test(NAME fa18_native_free_flight_location_${location} COMMAND fa18_native_free_flight_input_test
            ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/free-flight-location-${location}-$<CONFIG> ${location} 1 60)
    endforeach()
    foreach(rate 50 60)
        add_test(NAME fa18_native_free_flight_camera_${rate} COMMAND fa18_native_free_flight_input_test
            ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/free-flight-camera-${rate}-$<CONFIG> 2 1 ${rate} --camera)
    endforeach()
    add_executable(fa18_native_presentation_readouts_test ../tools/native/native_presentation_readouts_test.c)
    target_link_libraries(fa18_native_presentation_readouts_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_presentation_readouts COMMAND fa18_native_presentation_readouts_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/presentation-readouts-$<CONFIG>)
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
    add_test(NAME fa18_native_presentation_messages_fog COMMAND fa18_native_presentation_messages_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/presentation-messages-fog-$<CONFIG> --fog)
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
    add_executable(fa18_native_hud_tracking_test ../tools/native/native_hud_tracking_test.c)
    target_link_libraries(fa18_native_hud_tracking_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_hud_tracking COMMAND fa18_native_hud_tracking_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/hud-tracking-$<CONFIG>)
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
    add_executable(fa18_native_map_zoom_test ../tools/native/native_map_zoom_test.c)
    target_link_libraries(fa18_native_map_zoom_test PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_map_zoom COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_map_zoom.py --probe $<TARGET_FILE:fa18_native_map_zoom_test>
        --runner $<TARGET_FILE:fa18_native>)
    add_executable(fa18_native_gun_timing ../tools/native/native_gun_timing.c ../tools/native/gun_discovery.c)
    target_link_libraries(fa18_native_gun_timing PRIVATE fa18_native_runtime)
    add_test(NAME fa18_native_gun_timing COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_gun_timing.py --probe $<TARGET_FILE:fa18_native_gun_timing>)
    add_test(NAME fa18_native_gun_escort COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/check_desktop_mission_regression.py
        --runner $<TARGET_FILE:fa18_native>
        --fixtures ${PROJECT_SOURCE_DIR}/tools/native/fixtures/desktop-gun-escort-60
        --out ${PROJECT_SOURCE_DIR}/build/desktop-gun-escort-regression)
    foreach(component pcm_filter postflight_schedule qualification_sequence
                      mission_success campaign_session mission_flight_check recorded_patrol_input pcm_buffer
                      music_transition mode_two countermeasures host_keys scene_exit record_expiry presentation clearance)
        set(component_sources ../tools/native/native_${component}_test.c)
        if(component STREQUAL "mission_success" OR component STREQUAL "campaign_session" OR component STREQUAL "mission_flight_check")
            list(APPEND component_sources ../tools/native/mission_pilot.c)
        endif()
        if(component STREQUAL "mode_two")
            list(APPEND component_sources ../tools/native/gun_discovery.c)
        endif()
        add_executable(fa18_native_${component}_test ${component_sources})
        target_link_libraries(fa18_native_${component}_test PRIVATE fa18_native_runtime)
    endforeach()
    foreach(rate 25 30 50 60)
        foreach(raw 0 1)
            foreach(digit 2 5)
                add_test(NAME fa18_native_clearance_${rate}_${raw}_${digit} COMMAND ${Python3_EXECUTABLE}
                    ${PROJECT_SOURCE_DIR}/tools/native/run_component.py
                    --test $<TARGET_FILE:fa18_native_clearance_test>
                    --out ${PROJECT_SOURCE_DIR}/build/clearance-${rate}-${raw}-${digit}-$<CONFIG>
                    -- ${game_disk} @pilot ${rate} ${raw} ${digit})
            endforeach()
        endforeach()
    endforeach()
    if(FA18_COMPACT_VIDEO)
        add_test(NAME fa18_native_amiga_missions COMMAND ${Python3_EXECUTABLE}
            ${PROJECT_SOURCE_DIR}/tools/native/check_amiga_missions.py
            --runner $<TARGET_FILE:fa18_native_mission_flight_check_test>
            --out ${PROJECT_SOURCE_DIR}/build/amiga-missions-$<CONFIG>)
        set_tests_properties(fa18_native_amiga_missions PROPERTIES
            LABELS "amiga;gameplay;missions" RUN_SERIAL TRUE TIMEOUT 1800)
    endif()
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
    add_test(NAME fa18_native_fuel_pan COMMAND fa18_native_presentation_test
        ${game_disk} ${CMAKE_CURRENT_BINARY_DIR}/fuel-pan-pilot-$<CONFIG> 1 --fuel --cadence)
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
        add_test(NAME fa18_native_music_transition_${digit} COMMAND ${Python3_EXECUTABLE}
            ${PROJECT_SOURCE_DIR}/tools/native/run_component.py
            --test $<TARGET_FILE:fa18_native_music_transition_test>
            --out ${CMAKE_CURRENT_BINARY_DIR}/music-${digit}-$<CONFIG> --pilot-fixture region
            -- ${game_disk} @pilot ${digit})
    endforeach()
    # Countermeasure export is an original-oracle fixture with large RAM output;
    # retain its executable, while keeping default standalone checks bounded.
    add_test(NAME fa18_native_host_keys COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/tools/native/run_component.py
        --test $<TARGET_FILE:fa18_native_host_keys_test>
        --out ${CMAKE_CURRENT_BINARY_DIR}/host-keys-$<CONFIG> --pilot-fixture region
        -- ${game_disk} @pilot @frame)
    add_executable(fa18_native_practice_reposition_test ../tools/native/native_practice_reposition_test.c)
    target_link_libraries(fa18_native_practice_reposition_test PRIVATE fa18_native_runtime)
    foreach(rate 50 60)
        add_test(NAME fa18_native_practice_reposition_${rate} COMMAND ${Python3_EXECUTABLE}
            ${PROJECT_SOURCE_DIR}/tools/native/run_component.py
            --test $<TARGET_FILE:fa18_native_practice_reposition_test>
            --out ${PROJECT_SOURCE_DIR}/build/practice-reposition-${rate}-$<CONFIG>
            -- ${game_disk} @pilot ${rate})
    endforeach()
    foreach(mode 3 4 5 6 7 8)
        add_test(NAME fa18_native_mode_${mode} COMMAND ${Python3_EXECUTABLE}
            ${PROJECT_SOURCE_DIR}/tools/native/run_component.py
            --test $<TARGET_FILE:fa18_native_mode_two_test>
            --out ${CMAKE_CURRENT_BINARY_DIR}/mode-${mode}-$<CONFIG>
            -- ${game_disk} @pilot @frame ${mode})
    endforeach()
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
