add_executable(wow_asset_integration_tests ModelRegressionTests.cpp)

target_link_libraries(wow_asset_integration_tests PRIVATE
    wow::regression_support GTest::gtest_main)

file(TO_CMAKE_PATH "${WOW_REGRESSION_ASSET_ROOT}" WOW_INTEGRATION_ROOT)

configure_file(IntegrationPaths.h.in IntegrationPaths.h @ONLY)

target_include_directories(wow_asset_integration_tests PRIVATE ${CMAKE_CURRENT_BINARY_DIR})

include(GoogleTest)

gtest_discover_tests(wow_asset_integration_tests PROPERTIES LABELS integration)