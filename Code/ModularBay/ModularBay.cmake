add_library(ABDShared_ModularBay INTERFACE)
add_library(ABDShared::ModularBay ALIAS ABDShared_ModularBay)
target_include_directories(ABDShared_ModularBay INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}"
)
target_compile_features(ABDShared_ModularBay INTERFACE cxx_std_20)
