cmake_minimum_required(VERSION 3.24)
project(PreviewSelectionCheck LANGUAGES CXX)
find_package(Qt6 6.10 REQUIRED COMPONENTS Widgets Test)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

set(QBT_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../.." CACHE PATH "qBittorrent checkout")
set(source "${QBT_SOURCE}/src/gui")
set(gui "${CMAKE_CURRENT_BINARY_DIR}/gui")

# Keep the real widget, its Designer form, its delegate, and its progress
# painter unchanged. Only supply doubles for the application services.
foreach(file IN ITEMS previewselectdialog.cpp previewselectdialog.h previewselectdialog.ui
                      previewlistdelegate.cpp previewlistdelegate.h
                      progressbarpainter.cpp progressbarpainter.h)
    configure_file("${source}/${file}" "${gui}/${file}" COPYONLY)
endforeach()
foreach(file IN ITEMS base/bittorrent/torrent.h base/path.h base/preferences.h base/utils/fs.h
                      base/utils/misc.h base/utils/string.h base/settingvalue.h base/global.h
                      gui/uithememanager.h gui/utils.h)
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${file}" CONTENT "#include \"fixtures.h\"\n")
endforeach()
add_executable(check-preview check.cpp fixtures.h
    "${gui}/previewselectdialog.cpp" "${gui}/previewselectdialog.h" "${gui}/previewselectdialog.ui"
    "${gui}/previewlistdelegate.cpp" "${gui}/previewlistdelegate.h"
    "${gui}/progressbarpainter.cpp" "${gui}/progressbarpainter.h")
target_include_directories(check-preview PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}" "${gui}")
target_compile_definitions(check-preview PRIVATE QT_NO_CAST_FROM_ASCII QT_NO_CAST_TO_ASCII
    QT_USE_QSTRINGBUILDER QT_NO_CONTEXTLESS_CONNECT QT_STRICT_ITERATORS)
target_link_libraries(check-preview PRIVATE Qt6::Widgets Qt6::Test)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(check-preview PRIVATE -Wall -Wextra -Wpedantic)
endif()
enable_testing()
add_test(NAME preview-selection COMMAND check-preview)
set_tests_properties(preview-selection PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
