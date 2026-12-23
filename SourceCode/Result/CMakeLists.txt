add_library(TASResult STATIC
    ResultAnalyzer.h
    ResultAnalyzer.cpp
    ResultFileIO.h
    ResultFileIO.cpp
    ResultDeformedView.h
    ResultDeformedView.cpp
    ResultPage.h
    ResultPage.cpp
)

target_include_directories(TASResult PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(TASResult PUBLIC
    TASCore
    Qt5::Widgets
    Qt5::Gui
    Qt5::Core
)
