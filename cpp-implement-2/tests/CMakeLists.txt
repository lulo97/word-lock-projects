file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

foreach(test_source IN LISTS TEST_SOURCES)
    get_filename_component(test_name "${test_source}" NAME_WE)
    file(READ "${test_source}" test_source_text)

    add_executable(${test_name} "${test_source}")
    set_target_properties(${test_name} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests/$<CONFIG>"
    )
    target_include_directories(${test_name} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/support"
        "${CMAKE_SOURCE_DIR}/vendor")
    target_compile_definitions(${test_name} PRIVATE
        APP_EXE="$<TARGET_FILE:PomodoroLockCpp>"
        SOURCE_ROOT="${CMAKE_SOURCE_DIR}")
    target_link_libraries(${test_name} PRIVATE
        Catch2::Catch2WithMain
        pomodorolockcpp_core
        user32.lib
        shell32.lib
    )
    # Building a test rebuilds the app it launches, avoiding stale binaries.
    add_dependencies(${test_name} PomodoroLockCpp)

    add_test(NAME ${test_name} COMMAND ${test_name})
    if(test_source_text MATCHES "\\[runtime_parallel\\]")
        set(runtime_timeout 30)
        if(test_name STREQUAL "cpu_lerp_ema_reference")
            set(runtime_timeout 120)
        endif()
        # [runtime_parallel] tests launch the app but have been verified safe to
        # run concurrently with other tests, so they keep the runtime timeout
        # without taking the desktop lock.
        set_tests_properties(${test_name} PROPERTIES
            WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
            TIMEOUT ${runtime_timeout}
        )
    elseif(test_source_text MATCHES "\\[runtime\\]")
        set(runtime_timeout 30)
        if(test_name STREQUAL "cpu_lerp_ema_reference")
            set(runtime_timeout 120)
        endif()
        # Any test tagged [runtime] shares global window/focus state, so CTest
        # must never run two of them at the same time.
        set_tests_properties(${test_name} PROPERTIES
            WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
            TIMEOUT ${runtime_timeout}
            RESOURCE_LOCK desktop
        )
    else()
        set_tests_properties(${test_name} PROPERTIES
            WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
            TIMEOUT 10
        )
    endif()
endforeach()
