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

# 成员6：结果模块（后处理/展示/导出）单元与界面测试。
add_executable(TASResultTests
    TASResultTests.cpp
)

target_include_directories(TASResultTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(TASResultTests PRIVATE
    TASResult
    TASGui
    TASCore
    Qt5::Widgets
    Qt5::Gui
    Qt5::Core
    Qt5::Test
)

target_compile_definitions(TASResultTests PRIVATE
    TAS_SAMPLE_DIR="${CMAKE_SOURCE_DIR}/Models"
)

add_test(NAME TASResultTests COMMAND TASResultTests)
set_tests_properties(TASResultTests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# 成员2：模型导入、几何服务、二维显示与界面集成测试。
add_executable(TASModelTests
    TASModelTests.cpp
)

target_link_libraries(TASModelTests PRIVATE
    TASModel
    TASCore
    Qt5::Core
    Qt5::Test
)

target_compile_definitions(TASModelTests PRIVATE
    TAS_MODEL_DIR="${CMAKE_SOURCE_DIR}/Models"
    TAS_MODEL_TEST_DIR="${CMAKE_SOURCE_DIR}/TestCases/Model"
)

add_test(NAME TASModelTests COMMAND TASModelTests)

add_executable(TASModelGuiTests
    TASModelGuiTests.cpp
)

target_include_directories(TASModelGuiTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(TASModelGuiTests PRIVATE
    TASModel
    TASGui
    TASCore
    Qt5::Widgets
    Qt5::Gui
    Qt5::Core
    Qt5::Test
)

target_compile_definitions(TASModelGuiTests PRIVATE
    TAS_MODEL_DIR="${CMAKE_SOURCE_DIR}/Models"
    TAS_MODEL_TEST_DIR="${CMAKE_SOURCE_DIR}/TestCases/Model"
)

add_test(NAME TASModelGuiTests COMMAND TASModelGuiTests)
set_tests_properties(TASModelGuiTests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
