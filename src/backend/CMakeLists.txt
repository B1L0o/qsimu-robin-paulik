# Every .cpp under src/backend/ is compiled.
file(GLOB_RECURSE backend-src "*.cpp")

qsimu_add_library(qsimu-backend ${backend-src})
target_link_libraries(qsimu-backend PUBLIC qsimu-core)
