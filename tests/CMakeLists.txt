# Pure-logic tests of the economy: no SDL, Diligent or GPU.
add_executable(hv_tests main.cpp test_economy.cpp)
target_link_libraries(hv_tests PRIVATE hv_sim)
# SYSTEM: doctest's macros trip pedantic warnings we cannot fix.
target_include_directories(hv_tests SYSTEM PRIVATE "${BM_ENGINE_DIR}/third_party/doctest")
target_compile_definitions(hv_tests PRIVATE HV_CONTENT_FILE="${PROJECT_SOURCE_DIR}/assets/data/content.json")
bm_set_warnings(hv_tests)
add_test(NAME hv_tests COMMAND hv_tests)
