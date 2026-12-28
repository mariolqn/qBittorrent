cmake_minimum_required(VERSION 3.22)
project(RssLiveFilterCheck LANGUAGES CXX)
find_package(Qt6 6.10 REQUIRED COMPONENTS Widgets Test)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
if(NOT IS_DIRECTORY "${QBT_SOURCE}/src/gui/rss")
    message(FATAL_ERROR "Point QBT_SOURCE at a qBittorrent checkout.")
endif()
set(src "${CMAKE_CURRENT_BINARY_DIR}/src")
# Compile the original widget, article and item sources with a small in-memory
# feed. The checkout's build scripts and the full client are not needed.
foreach(file IN ITEMS base/global.h base/rss/rss_article.cpp base/rss/rss_article.h
                      base/rss/rss_item.cpp base/rss/rss_item.h base/rss/rss_folder.h base/rss/rss_folder.cpp
                      gui/rss/articlelistwidget.cpp gui/rss/articlelistwidget.h)
    configure_file("${QBT_SOURCE}/src/${file}" "${src}/${file}" COPYONLY)
endforeach()
foreach(file IN ITEMS base/rss/rss_feed.h base/bittorrent/torrentdescriptor.h
                      gui/uithememanager.h gui/utils.h)
    file(WRITE "${src}/${file}" "#include \"fixture.h\"\n")
endforeach()
add_executable(rss-test rss-test.cpp fixture.h
    "${src}/base/rss/rss_article.cpp" "${src}/base/rss/rss_item.cpp"
    "${src}/base/rss/rss_folder.cpp" "${src}/gui/rss/articlelistwidget.cpp")
target_include_directories(rss-test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${src}")
target_link_libraries(rss-test PRIVATE Qt6::Test Qt6::Widgets)
target_compile_definitions(rss-test PRIVATE QT_FORCE_ASSERTS QT_NO_CAST_FROM_ASCII
    QT_NO_CAST_TO_ASCII QT_NO_CAST_FROM_BYTEARRAY QT_NO_CONTEXTLESS_CONNECT
    QT_STRICT_ITERATORS QT_USE_QSTRINGBUILDER)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(rss-test PRIVATE -Wall -Wextra -Werror -pedantic-errors)
endif()
enable_testing()
add_test(NAME rss-live-filter COMMAND rss-test)
set_tests_properties(rss-live-filter PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
