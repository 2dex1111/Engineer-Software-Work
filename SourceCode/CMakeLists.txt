add_subdirectory(Common)
add_subdirectory(Load)
add_subdirectory(MainWindow)
add_subdirectory(Result)
add_subdirectory(App)

if(BUILD_TESTING)
    add_subdirectory(Tests)
endif()
