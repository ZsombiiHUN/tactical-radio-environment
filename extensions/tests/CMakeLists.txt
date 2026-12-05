# Stand-in for the TeamSpeak client that loads the plugin DLL, used by test_e2e.py
add_executable(ts_host ts_host.cpp)
target_include_directories(ts_host PRIVATE ${PROJECT_SOURCE_DIR}/src/ACRE2TS/inc)
target_compile_features(ts_host PRIVATE cxx_std_17)
set_target_properties(ts_host PROPERTIES FOLDER Tests)
