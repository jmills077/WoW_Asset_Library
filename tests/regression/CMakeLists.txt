add_library(wow_regression_support STATIC
    Checksum.cpp
    Checksum.h
)

add_library(wow::regression_support ALIAS
    wow_regression_support
)

target_include_directories(wow_regression_support PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(wow_regression_support PUBLIC
    cxx_std_20
)