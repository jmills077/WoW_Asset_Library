add_library(wow_regression_support STATIC
    Checksum.cpp
    Checksum.h
    RegressionSnapshot.h
    SnapshotSerializer.h
    SnapshotSerializer.cpp
    SnapshotCapture.h
    SnapshotCapture.cpp
    SnapshotComparison.h
    SnapshotComparison.cpp
)
add_library(wow::regression_support ALIAS wow_regression_support)
target_include_directories(wow_regression_support PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(wow_regression_support PUBLIC cxx_std_20)
target_link_libraries(wow_regression_support PUBLIC wow::assets PRIVATE nlohmann_json::nlohmann_json)

add_executable(wow_regression_capture main.cpp)
target_link_libraries(wow_regression_capture PRIVATE wow::regression_support)

add_executable(wow_regression_benchmark BenchmarkMain.cpp)
target_link_libraries(wow_regression_benchmark PRIVATE wow::regression_support)
