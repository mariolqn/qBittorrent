cmake_minimum_required(VERSION 3.24)
project(PeerDisplayCheck LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_FIND_PACKAGE_PREFER_CONFIG ON)
find_package(Qt6 6.10 REQUIRED COMPONENTS Core CorePrivate Network Widgets)
find_package(LibtorrentRasterbar 2.1 REQUIRED CONFIG COMPONENTS torrent-rasterbar)
set(minLibtorrentVersion 2.0.10)
get_filename_component(root "${QBT_SOURCE}" ABSOLUTE)
set(src "${root}/src")
include("${root}/cmake/Modules/CommonConfig.cmake")
# Keep the view, proxy, bitfield conversion and formatting code intact.
set(view "${CMAKE_CURRENT_BINARY_DIR}/view")
foreach(file IN ITEMS peerlistwidget.cpp peerlistwidget.h peerlistsortmodel.cpp peerlistsortmodel.h)
    configure_file("${src}/gui/properties/${file}" "${view}/${file}" COPYONLY)
endforeach()
foreach(file IN ITEMS base/bittorrent/session.h base/bittorrent/torrent.h base/bittorrent/torrentinfo.h
                       base/logger.h base/net/geoipmanager.h base/net/reverseresolution.h base/preferences.h
                       base/utils/misc.h gui/uithememanager.h gui/utils/keysequence.h
                       view/peersadditiondialog.h view/propertieswidget.h)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/${file}" "#include \"fixtures.h\"\n")
endforeach()
add_library(display STATIC
    fixtures.h "${view}/peerlistwidget.cpp" "${view}/peerlistsortmodel.cpp"
    "${src}/base/bittorrent/peeraddress.cpp" "${src}/base/bittorrent/ltqbitarray.cpp"
    "${src}/base/utils/string.cpp" "${src}/base/utils/bytearray.cpp")
target_include_directories(display PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}"
    "${view}" "${src}")
target_link_libraries(display PUBLIC Qt6::CorePrivate Qt6::Widgets Qt6::Network
    LibtorrentRasterbar::torrent-rasterbar qbt_common_cfg)
target_link_options(display INTERFACE LINKER:-dead_strip)
foreach(revision IN ITEMS base head)
    add_executable("show-${revision}" main.cpp "${CMAKE_CURRENT_SOURCE_DIR}/${revision}.cpp")
    target_include_directories("show-${revision}" PRIVATE "${src}/base/bittorrent")
    target_link_libraries("show-${revision}" PRIVATE display)
endforeach()
