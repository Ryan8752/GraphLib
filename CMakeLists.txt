cmake_minimum_required(VERSION 3.16)

project(graphlib VERSION 1.0.0 LANGUAGES CXX)

option(GRAPHLIB_BUILD_TESTS "Build graphlib tests" ON)
option(GRAPHLIB_BUILD_EXAMPLES "Build graphlib examples" ON)
# 压力测试默认不加入 ctest，避免拖慢常规回归；需要时手动运行
#   build/graphlib_tests --group stress
# 或配置 -DGRAPHLIB_ENABLE_STRESS_TESTS=ON 后执行 `ctest -R graphlib_stress`。
option(GRAPHLIB_ENABLE_STRESS_TESTS "Add opt-in stress tests to CTest" OFF)
option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang)" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

if(ENABLE_SANITIZERS)
    if(MSVC)
        message(FATAL_ERROR "ENABLE_SANITIZERS is only supported with GCC or Clang")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -g)
    add_link_options(-fsanitize=address,undefined)
endif()

add_library(graphlib STATIC
    src/core/graph.cpp
    src/core/digraph.cpp
    src/traversal/dfs.cpp
    src/traversal/bfs.cpp
    src/traversal/bipartite.cpp
    src/traversal/cut_vertices.cpp
    src/traversal/bridges.cpp
    src/traversal/biconnected_components.cpp
    src/euler/euler_trail.cpp
    src/euler/fleury.cpp
    src/euler/hierholzer.cpp
    src/euler/euler_partition.cpp
    src/directed/tarjan_scc.cpp
    src/directed/strong_orientation.cpp
    src/directed/ford_fulkerson.cpp
    src/directed/dinic.cpp
    src/matching/hungarian.cpp
    src/matching/hopcroft_karp.cpp
    src/matching/blossom.cpp
    src/matching/maximal_matching.cpp
    src/matching/minimum_edge_cover.cpp
    src/matching/min_weight_perfect.cpp
    src/matching/blossom_min_weight_perfect.cpp
    src/covering/vertex_cover_approx.cpp
    src/covering/independent_set_approx.cpp
    src/covering/dominating_set_approx.cpp
    src/coloring/mdmatching.cpp
    src/coloring/dcec.cpp
    src/coloring/mishra_gries.cpp
    src/coloring/greedy_vertex_coloring.cpp
    src/planarity/dmp.cpp
    src/shortest_path/topological_sort.cpp
    src/shortest_path/dijkstra.cpp
    src/shortest_path/bellman_ford.cpp
    src/shortest_path/dag_shortest_path.cpp
    src/shortest_path/extend_shortest_paths.cpp
    src/shortest_path/slow_apsp.cpp
    src/shortest_path/faster_apsp.cpp
    src/shortest_path/floyd_warshall.cpp
    src/shortest_path/transitive_closure.cpp
    src/shortest_path/johnson.cpp
    src/mst/prim.cpp
    src/mst/kruskal.cpp
    src/mst/generic_mst.cpp
    src/mst/chinese_postman.cpp
)

target_include_directories(graphlib PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
if(MSVC)
    # 公共头文件含 UTF-8 中文注释：通过接口传递 /utf-8，避免 MSVC 消费方按本地代码页解析失败。
    target_compile_options(graphlib PUBLIC /utf-8)
endif()
target_compile_features(graphlib PUBLIC cxx_std_17)

# 安装与导出（find_package(graphlib CONFIG) 后链接 graphlib::graphlib）
install(TARGETS graphlib
    EXPORT graphlibTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/graphlib
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(EXPORT graphlibTargets
    FILE graphlibConfig.cmake
    NAMESPACE graphlib::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/graphlib
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/graphlibConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/graphlibConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/graphlib
)

if(GRAPHLIB_BUILD_EXAMPLES)
    add_executable(graphlib_demo examples/quickstart.cpp)
    target_link_libraries(graphlib_demo PRIVATE graphlib)

    add_executable(graphlib_gallery examples/gallery.cpp)
    target_link_libraries(graphlib_gallery PRIVATE graphlib)

    # OJ 应用示例：完整程序，标准输入输出，可直接对拍 OJ 测试数据。
    add_executable(graphlib_oj_p1007 examples/oj/p1007_shortest_path.cpp)
    target_link_libraries(graphlib_oj_p1007 PRIVATE graphlib)

    add_executable(graphlib_oj_p1017 examples/oj/p1017_shortest_path_changes.cpp)
    target_link_libraries(graphlib_oj_p1017 PRIVATE graphlib)
endif()

if(GRAPHLIB_BUILD_TESTS)
    enable_testing()

    add_executable(graphlib_tests
        tests/test_main.cpp
        tests/test_core.cpp
        tests/test_traversal.cpp
        tests/test_euler.cpp
        tests/test_directed.cpp
        tests/test_matching.cpp
        tests/test_shortest_path.cpp
        tests/test_apsp.cpp
        tests/test_mst.cpp
        tests/test_chinese_postman.cpp
        tests/test_max_flow.cpp
        tests/test_covering.cpp
        tests/test_edge_coloring.cpp
        tests/test_coloring.cpp
        tests/test_planarity.cpp
        tests/test_stress.cpp
    )
    target_link_libraries(graphlib_tests PRIVATE graphlib)

    add_test(NAME graphlib_all COMMAND graphlib_tests)

    # 每新增一个测试组，在这里追加组名（与 tests/*.cpp 的 TEST_GROUP 一致）。
    set(GRAPHLIB_TEST_GROUPS core traversal euler directed matching shortest_path apsp mst chinese_postman max_flow covering edge_coloring coloring planarity)
    foreach(group IN LISTS GRAPHLIB_TEST_GROUPS)
        add_test(NAME graphlib_${group} COMMAND graphlib_tests --group ${group})
    endforeach()

    # `stress` 是 opt-in 测试组：默认全量运行会跳过，只有显式 --group 才执行。
    if(GRAPHLIB_ENABLE_STRESS_TESTS)
        add_test(NAME graphlib_stress COMMAND graphlib_tests --group stress)
    endif()
endif()
