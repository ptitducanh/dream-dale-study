cmake_minimum_required(VERSION 3.24)
project(hearthvale LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# The engine checkout next to this folder; point BM_ENGINE_DIR elsewhere (or at a submodule) to use another one.
set(BM_ENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../bm-engine" CACHE PATH "bm-engine checkout")
add_subdirectory("${BM_ENGINE_DIR}" bm-engine)

enable_testing()

# The economy simulation: plain C++, no engine, so it runs headless (tests, offline catch-up).
# nlohmann/json is the engine's vendored copy (header only).
set(HV_JSON_INCLUDE "${BM_ENGINE_DIR}/third_party/DiligentTools/ThirdParty/json/single_include")
add_library(hv_sim STATIC sim/content.cpp sim/economy.cpp sim/save.cpp)
target_include_directories(hv_sim PUBLIC sim)
target_include_directories(hv_sim SYSTEM PRIVATE "${HV_JSON_INCLUDE}")
bm_set_warnings(hv_sim)

bm_add_game(hearthvale
  SOURCES src/main.cpp src/autopilot.cpp src/director.cpp src/hud.cpp src/world_components.cpp
  ASSETS assets)
target_link_libraries(hearthvale PRIVATE hv_sim)
target_include_directories(hearthvale SYSTEM PRIVATE "${HV_JSON_INCLUDE}")

add_subdirectory(tests)

# Smoke tests need a GPU. Each gets its own save folder so they never touch the real save or each other.
set(HV_SCRATCH "${CMAKE_CURRENT_BINARY_DIR}/save_scratch")
add_test(NAME hv_smoke COMMAND hearthvale --new --frames=60)
add_test(NAME hv_gather_smoke COMMAND hearthvale --new --frames=600 --hold-keys=a)
add_test(NAME hv_touch_smoke COMMAND hearthvale --new --frames=600 "--touch=stick:0.5,0.6>0.4,0.6")
# The bot plays the first six goals (market, selling, bridge, stone, lumber mill) through the real game.
add_test(NAME hv_autoplay_smoke COMMAND hearthvale --new --autoplay --no-vsync --frames=12000)
foreach(t hv_smoke hv_gather_smoke hv_touch_smoke hv_autoplay_smoke)
  set_tests_properties(${t} PROPERTIES LABELS gpu ENVIRONMENT "BM_USER_DATA_DIR=${HV_SCRATCH}/${t}")
endforeach()
set_tests_properties(hv_smoke PROPERTIES PASS_REGULAR_EXPRESSION "hud: loaded.*hv: shutdown done")
set_tests_properties(hv_gather_smoke hv_touch_smoke PROPERTIES PASS_REGULAR_EXPRESSION "harvest: wood.*hv: shutdown done")
set_tests_properties(hv_autoplay_smoke PROPERTIES PASS_REGULAR_EXPRESSION "autoplay: goal 6 done.*hv: shutdown done")
