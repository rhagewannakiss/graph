add_library(flags INTERFACE)

target_compile_features(flags
    INTERFACE
        cxx_std_20
)

target_compile_options(flags
    INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wconversion
        -Wsign-conversion

        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
        $<$<CONFIG:Debug>:-fno-omit-frame-pointer>
)

target_link_options(flags
    INTERFACE
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)
