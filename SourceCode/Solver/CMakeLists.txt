add_library(TASSolver STATIC
    OpenRadiossDeck.h
    OpenRadiossDeck.cpp
    SolverInputValidator.h
    SolverInputValidator.cpp
    OpenRadiossResult.h
    OpenRadiossResult.cpp
    SolverService.h
    SolverService.cpp
    SolverPage.h
    SolverPage.cpp
)

target_include_directories(TASSolver PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(TASSolver PUBLIC
    TASCore
    TASQuality
    TASResult
    Qt5::Widgets
    Qt5::Gui
    Qt5::Core
)
