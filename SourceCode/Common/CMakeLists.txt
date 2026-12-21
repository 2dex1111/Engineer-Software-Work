add_library(TASCore STATIC
    TASDataTypes.h
    TASProject.h
    TASProject.cpp
    ProjectManager.h
    ProjectManager.cpp
    TASModuleKeys.h
)

target_include_directories(TASCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(TASCore PUBLIC
    Qt5::Core
)
