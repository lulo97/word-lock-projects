cmake_minimum_required(VERSION 3.20)

project(PomodoroLockCpp LANGUAGES CXX)

if(MSVC)
    add_compile_options(/MP /Bt+)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Pin the exe location so assets and the exe always share one directory.
# (Single-config generators such as Ninja: build/PomodoroLockCpp.exe)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(WEBVIEW_ASSET_DIR "${CMAKE_BINARY_DIR}")

find_package(unofficial-webview2 CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)

file(GLOB CORE_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/src/config/*.cpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/src/selection/*.cpp")
list(APPEND CORE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/vendor/japanese_draw_unit_seed_data.cpp")
list(REMOVE_ITEM CORE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")

# Both the app and the unit tests link this library, so pure helpers are
# reachable from fast tests without launching the GUI.
add_library(pomodorolockcpp_core STATIC ${CORE_SOURCES})
target_compile_definitions(pomodorolockcpp_core PUBLIC UNICODE _UNICODE)
target_include_directories(pomodorolockcpp_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(pomodorolockcpp_core PUBLIC
    shell32.lib
    dxgi.lib
    pdh.lib
    winhttp.lib
    unofficial::sqlite3::sqlite3
    unofficial::webview2::webview2
)

add_executable(${PROJECT_NAME} WIN32
    "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/app.rc"
)
target_link_libraries(${PROJECT_NAME} PRIVATE pomodorolockcpp_core)

# ---------------------------------------------------------------------------
# WebView2 assets (plain HTML/CSS/JS/models) copied next to the executable.
#
# Each copy is a real OUTPUT rule with DEPENDS on the source file, so Ninja
# re-copies it whenever the source changes, even if the exe does not relink.
# Outputs are collected in a global property and hung off one ALL target that
# the exe depends on.
# ---------------------------------------------------------------------------
set_property(GLOBAL PROPERTY WEBVIEW_ASSET_OUTPUTS "")

function(copy_webview_asset source_file asset_name)
    set(dest "${WEBVIEW_ASSET_DIR}/${asset_name}")
    get_filename_component(dest_dir "${dest}" DIRECTORY)
    add_custom_command(
        OUTPUT "${dest}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${dest_dir}"
        COMMAND ${CMAKE_COMMAND} -E copy "${source_file}" "${dest}"
        DEPENDS "${source_file}"
        VERBATIM
    )
    set_property(GLOBAL APPEND PROPERTY WEBVIEW_ASSET_OUTPUTS "${dest}")
endfunction()

# Copies every file under source_dir into dest_subdir, tracking each file.
function(copy_webview_dir source_dir dest_subdir)
    file(GLOB_RECURSE dir_files
         RELATIVE "${source_dir}"
         CONFIGURE_DEPENDS
         "${source_dir}/*")
    foreach(rel_file IN LISTS dir_files)
        copy_webview_asset("${source_dir}/${rel_file}" "${dest_subdir}/${rel_file}")
    endforeach()
endfunction()

foreach(asset settings.html settings.js settings-device.js settings-init.js ignoreWords.html ignoreWordsUI.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/settings/${asset}" "${asset}")
endforeach()

foreach(asset taskLog.html taskLog.js taskLog-view.js taskLog-init.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/task_log/${asset}" "${asset}")
endforeach()

foreach(asset englishWordLog.html englishWordLog.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/english_word_log/${asset}" "${asset}")
endforeach()

foreach(asset ui.css themes.css info-render.js chat.js chat-render.js chat-health.js chat-send.js chat-ui-resize.js chat-ui.js chat.css marked.min.js purify.min.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/ui/${asset}" "${asset}")
endforeach()

copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/tts/speakUI.js" "speakUI.js")
copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/tts/speakUI-actions.js" "speakUI-actions.js")
copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/boot_script.js" "boot_script.js")
copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/boot_script_events.js" "boot_script_events.js")
copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/favicon.ico" "favicon.ico")

foreach(asset english.html englishInfo.html english.js englishInfo.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/english/${asset}" "${asset}")
endforeach()

foreach(asset japanese.html japaneseInfo.html japanese.js japaneseInfo.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/japanese/${asset}" "${asset}")
endforeach()

foreach(asset alphabet.html alphabet.css japanese-draw-unit-score.js japanese-draw-unit-score-shape.js japanese-draw-unit-pad.js japanese-draw-unit-pad-draw.js alphabet-state.js alphabet.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/alphabet/${asset}" "${asset}")
endforeach()

foreach(asset mcq.html mcqResult.html mcq-clipboard.js mcq.js mcqResult.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/mcq/${asset}" "${asset}")
endforeach()

# Both workout screens share the YOLO engine and its ONNX Runtime assets.
# Scripts are deployed into per-task folders; the HTML pages stay at the asset
# root so their relative model/asset URLs keep resolving correctly.
foreach(asset workout-pose.js pose-detect.js cpu-lerp-ema.js cpu-lerp-ema-lerp.js cpu-lerp-ema-pipeline.js cpu-lerp-ema-pipeline-run.js workout-info.js calorie-popup.js yolo-tracker-filter.js yolo-tracker.js yolo-tracker-worker.js yolo-tracker-worker-msg.js yolo-tracker-detect.js yolo-tracker-backend.js yolo-tracker-session.js yolo-worker.js yolo-worker-decode.js yolo-worker-run.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/workout/${asset}" "workout/${asset}")
endforeach()

copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/dumbbell/dumbbell.html" "dumbbell.html")
foreach(asset rep-counter.js overlay.js pose-tracker-mock.js pose-tracker-detect.js pose-tracker.js pose-select.js dumbbell.js dumbbell-ui.js dumbbell-pose.js dumbbell-reference.js dumbbell-start.js dumbbell-main.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/dumbbell/${asset}" "dumbbell/${asset}")
endforeach()

copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/squat/squat.html" "squat.html")
foreach(asset squat-counter.js squat-counter-rep.js squat-counter-calib.js squat-counter-two-point.js squat-counter-four-point.js squat.js squat-mock.js squat-ui.js squat-draw-four.js squat-draw-two.js squat-pose.js squat-main.js squat-start.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/squat/${asset}" "squat/${asset}")
endforeach()

foreach(model yolo11n-pose-img-size-320.onnx)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/vendor/${model}" "${model}")
endforeach()
copy_webview_dir("${CMAKE_CURRENT_SOURCE_DIR}/vendor/onnxruntime" "onnxruntime")

copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/vendor/pose_landmarker_heavy.task"
                   "pose_landmarker_heavy.task")
copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/vendor/mediapipe/vision_bundle.mjs"
                   "mediapipe/vision_bundle.mjs")
copy_webview_dir("${CMAKE_CURRENT_SOURCE_DIR}/vendor/mediapipe/wasm" "mediapipe/wasm")
copy_webview_dir(
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/cpu_lerp_ema/frames"
    "cpu_lerp_ema_reference_frames")

get_property(WEBVIEW_ALL_ASSET_OUTPUTS GLOBAL PROPERTY WEBVIEW_ASSET_OUTPUTS)
add_custom_target(copy_webview_assets ALL DEPENDS ${WEBVIEW_ALL_ASSET_OUTPUTS})
add_dependencies(${PROJECT_NAME} copy_webview_assets)

# WebView2Loader.dll must sit next to the executable.
set(WEBVIEW2_LOADER_RELEASE "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin/WebView2Loader.dll")
set(WEBVIEW2_LOADER_DEBUG "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/debug/bin/WebView2Loader.dll")
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<$<CONFIG:Debug>:${WEBVIEW2_LOADER_DEBUG}>$<$<NOT:$<CONFIG:Debug>>:${WEBVIEW2_LOADER_RELEASE}>"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/WebView2Loader.dll"
)

include(CTest)
if(BUILD_TESTING)
    find_package(Catch2 CONFIG REQUIRED)
    add_subdirectory(tests)
endif()