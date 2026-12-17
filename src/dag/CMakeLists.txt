add_library(dag
    cfg.cpp
    dag.cpp
)

target_include_directories(dag
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(dag
    PUBLIC
        flags
)
