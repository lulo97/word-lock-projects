cmake_minimum_required(VERSION 3.20)

project(PomodoroLockCpp LANGUAGES CXX)

option(BUILD_TIMING "Enable MSVC compile timing diagnostics (/Bt+ and /d2cgsummary)" OFF)

if(MSVC)
    add_compile_options(/MP)
    if(BUILD_TIMING)
        add_compile_options(/Bt+ /d2cgsummary)
    endif()
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(unofficial-webview2 CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)

file(GLOB CORE_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/src/config/*.cpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/src/selection/*.cpp")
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

# WebView2 screens are plain HTML/CSS copied next to the executable.
function(copy_webview_asset source_file asset_name)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${source_file}"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/${asset_name}"
    )
endfunction()

foreach(asset settings.html settings.js ignoreWords.html ignoreWordsUI.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/settings/${asset}" "${asset}")
endforeach()

foreach(asset taskLog.html taskLog.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/task_log/${asset}" "${asset}")
endforeach()

foreach(asset ui.css themes.css info-render.js chat.js chat.css marked.min.js purify.min.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/ui/${asset}" "${asset}")
endforeach()

copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/tts/speakUI.js" "speakUI.js")
copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/favicon.ico" "favicon.ico")

foreach(asset english.html englishInfo.html english.js englishInfo.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/english/${asset}" "${asset}")
endforeach()

foreach(asset japanese.html japaneseInfo.html japanese.js japaneseInfo.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/japanese/${asset}" "${asset}")
endforeach()

foreach(asset alphabet.html alphabet.css japanese-draw-unit-score.js japanese-draw-unit-pad.js alphabet.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/alphabet/${asset}" "${asset}")
endforeach()

foreach(asset mcq.html mcqResult.html mcq.js mcqResult.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/mcq/${asset}" "${asset}")
endforeach()

# Both workout screens share the YOLO engine and its ONNX Runtime assets.
# Scripts are deployed into per-task folders; the HTML pages stay at the asset
# root so their relative model/asset URLs keep resolving correctly.
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/workout"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/dumbbell"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/squat"
)

foreach(asset workout-pose.js workout-info.js calorie-popup.js yolo-tracker.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/workout/${asset}" "workout/${asset}")
endforeach()

copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/dumbbell/dumbbell.html" "dumbbell.html")
foreach(asset rep-counter.js overlay.js pose-tracker.js pose-select.js dumbbell.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/dumbbell/${asset}" "dumbbell/${asset}")
endforeach()

copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/squat/squat.html" "squat.html")
foreach(asset squat-counter.js squat.js)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/src/squat/${asset}" "squat/${asset}")
endforeach()

foreach(model yolo11n-pose.onnx yolo11s-pose.onnx)
    copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/${model}" "${model}")
endforeach()
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/src/workout/onnxruntime"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/onnxruntime"
)

copy_webview_asset("${CMAKE_CURRENT_SOURCE_DIR}/pose_landmarker_heavy.task"
                   "pose_landmarker_heavy.task")
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/mediapipe/wasm"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/vendor/mediapipe/vision_bundle.mjs"
            "$<TARGET_NAME_DIR:${PROJECT_NAME}>/mediapipe/vision_bundle.mjs"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/vendor/mediapipe/wasm"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/mediapipe/wasm"
)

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