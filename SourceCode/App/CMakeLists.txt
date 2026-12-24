set(TAS_APP_SOURCES
    main.cpp
    TASModuleInstaller.h
    TASModuleInstaller.cpp
)

if(TAS_ENABLE_FASTCAE)
    list(APPEND TAS_APP_SOURCES
        TASMainWindowGenerator.h
        TASMainWindowGenerator.cpp
        TASApplicationFactories.h
    )
endif()

add_executable(TASApp WIN32
    ${TAS_APP_SOURCES}
)

target_include_directories(TASApp PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(TASApp PRIVATE
    TASSolver
    TASModel
    TASLoad
    TASParameter
    TASResult
    TASGui
    TASCore
    Qt5::Widgets
    Qt5::Gui
    Qt5::Core
)

if(TAS_ENABLE_FASTCAE)
    target_link_libraries(TASApp PRIVATE Qt5::Network)
    target_compile_definitions(TASApp PRIVATE TAS_WITH_FASTCAE)
    target_include_directories(TASApp PRIVATE
        ${TAS_FASTCAE_ROOT}
    )
    target_link_libraries(TASApp PRIVATE
        "${TAS_FASTCAE_BIN_DIR}/FITKCore.lib"
        "${TAS_FASTCAE_BIN_DIR}/FITKAppFramework.lib"
    )

    # FastCAE 运行时 DLL 复制到可执行文件目录；Qt 运行时由部署脚本或 PATH 提供。
    add_custom_command(TARGET TASApp POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${TAS_FASTCAE_BIN_DIR}/FITKCore.dll"
            "$<TARGET_FILE_DIR:TASApp>/FITKCore.dll"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${TAS_FASTCAE_BIN_DIR}/FITKAppFramework.dll"
            "$<TARGET_FILE_DIR:TASApp>/FITKAppFramework.dll"
        COMMENT "Copy FastCAE runtime DLLs for TASApp"
    )
endif()
