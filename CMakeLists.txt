cmake_minimum_required(VERSION 3.19)
project(second-project LANGUAGES CXX)


#set(CMAKE_PREFIX_PATH "D:/QtOpen/6.12.1/mingw_64")
find_package(Qt6 REQUIRED COMPONENTS Core Widgets LinguistTools)

qt_standard_project_setup()

qt_add_executable(second-project

    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
)

qt_add_translations(
    TARGETS second-project
    TS_FILES second-project_zh_CN.ts
)

target_link_libraries(second-project
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS second-project
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET second-project
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
