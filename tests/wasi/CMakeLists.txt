# Tests for what single-threaded WASI adds: a wait that needs queued work
# crashes, dispatch_async never runs its block inline, dispatch_main() runs
# work and crashes when idle, and the host event loop SPI. They use the
# bsdtests harness one level up.
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/.. ${CMAKE_CURRENT_BINARY_DIR}/..)

foreach(test
    blocking_waits
    nested_wait
    timed_wait
    dispatch_main_work
    dispatch_main_idle
    deferred_submission
    wall_timer
    serial_lane_fairness
    wait_diagnostics
    scheduler_no_pump
    scheduler_pump
    main_queue_perform
    host_timer)
  add_unit_test(dispatch_wasi_${test}
                SOURCES
                  dispatch_wasi_${test}.c)
endforeach()

# These tests pass when the guest crashes with the expected diagnostic.
# The exit status is ignored and the output must contain the message.
set_tests_properties(dispatch_wasi_nested_wait PROPERTIES
  PASS_REGULAR_EXPRESSION "Deadlock: semaphore wait on single-threaded WASI")
set_tests_properties(dispatch_wasi_dispatch_main_idle PROPERTIES
  PASS_REGULAR_EXPRESSION "dispatch_main\\(\\) with no work or timer")
set_tests_properties(dispatch_wasi_wait_diagnostics PROPERTIES
  PASS_REGULAR_EXPRESSION
    "Deadlock: dispatch_sync or dispatch_async_and_wait on single-threaded WASI")
add_unit_test(dispatch_wasi_wait_diagnostics_top_level
              SOURCES
                dispatch_wasi_wait_diagnostics.c)
target_compile_definitions(dispatch_wasi_wait_diagnostics_top_level PRIVATE
  WAIT_DIAGNOSTICS_TOP_LEVEL=1)
set_tests_properties(dispatch_wasi_wait_diagnostics_top_level PROPERTIES
  PASS_REGULAR_EXPRESSION
    "Deadlock: semaphore wait on single-threaded WASI")
set_tests_properties(dispatch_wasi_scheduler_pump PROPERTIES
  PASS_REGULAR_EXPRESSION "Scheduler ran Dispatch inline")
