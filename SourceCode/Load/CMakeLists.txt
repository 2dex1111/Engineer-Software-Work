add_library(TASLoad STATIC
    LoadMath.h
    LoadConditionService.h
    LoadConditionService.cpp
    LoadPage.h
    LoadPage.cpp
    BoundaryPage.h
    BoundaryPage.cpp
)
target_include_directories(TASLoad PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(TASLoad PUBLIC TASCore Qt5::Widgets Qt5::Gui Qt5::Core)
