add_library(TASQuality STATIC
    InputValidator.h
    InputValidator.cpp
    ErrorHandler.h
    ErrorHandler.cpp
    AppLogger.h
    AppLogger.cpp
)

target_include_directories(TASQuality PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(TASQuality PUBLIC
    TASCore
    Qt5::Core
)
