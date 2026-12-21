add_executable(TASCoreTests
    TASCoreTests.cpp
)

target_include_directories(TASCoreTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(TASCoreTests PRIVATE
    TASCore
    Qt5::Core
    Qt5::Test
)

target_compile_definitions(TASCoreTests PRIVATE
    TAS_SAMPLE_DIR="${CMAKE_SOURCE_DIR}/Models"
)

add_test(NAME TASCoreTests COMMAND TASCoreTests)

add_executable(TASGuiTests
    TASGuiTests.cpp
)

target_include_directories(TASGuiTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(TASGuiTests PRIVATE
    TASGui
    TASCore
    Qt5::Widgets
    Qt5::Gui
    Qt5::Core
    Qt5::Test
)

add_test(NAME TASGuiTests COMMAND TASGuiTests)
set_tests_properties(TASGuiTests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(MaterialTests MaterialTests.cpp)
target_link_libraries(MaterialTests PRIVATE TASGui Qt5::Test)
add_test(NAME MaterialTests COMMAND MaterialTests)
set_tests_properties(MaterialTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)
target_compile_definitions(MaterialTests PRIVATE TAS_SAMPLE_DIR="${CMAKE_SOURCE_DIR}/Models")
