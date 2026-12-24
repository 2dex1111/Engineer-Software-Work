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

# 成员4：独立数学核心及 Qt 服务/界面回归
add_executable(TASLoadMathTests TASLoadMathTests.cpp)
target_include_directories(TASLoadMathTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
add_test(NAME TASLoadMathTests COMMAND TASLoadMathTests)

add_executable(TASLoadTests TASLoadTests.cpp)
target_link_libraries(TASLoadTests PRIVATE TASLoad Qt5::Test)
add_test(NAME TASLoadTests COMMAND TASLoadTests)

add_executable(TASLoadGuiTests TASLoadGuiTests.cpp)
target_link_libraries(TASLoadGuiTests PRIVATE TASGui TASLoad Qt5::Test)
add_test(NAME TASLoadGuiTests COMMAND TASLoadGuiTests)
set_tests_properties(TASLoadGuiTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# 成员5：求解器测试用假 OpenRadioss（Starter/Engine 共用，按输入文件名区分阶段）
add_executable(TASFakeRadioss TASFakeRadioss.cpp)
target_link_libraries(TASFakeRadioss PRIVATE Qt5::Core)

# 成员5：求解模块输入生成、结果解析、轴力换算、服务调用与页面集成
add_executable(TASSolverTests TASSolverTests.cpp)
target_include_directories(TASSolverTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(TASSolverTests PRIVATE
    TASSolver
    TASResult
    TASGui
    TASCore
    Qt5::Widgets
    Qt5::Gui
    Qt5::Core
    Qt5::Test
)
add_dependencies(TASSolverTests TASFakeRadioss)
add_test(NAME TASSolverTests COMMAND TASSolverTests)
set_tests_properties(TASSolverTests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# 成员7：统一输入校验、错误转换与结构化日志。
add_executable(TASQualityTests
    TASQualityTests.cpp
)

target_include_directories(TASQualityTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(TASQualityTests PRIVATE
    TASQuality
    TASCore
    Qt5::Core
    Qt5::Test
)

add_test(NAME TASQualityTests COMMAND TASQualityTests)
