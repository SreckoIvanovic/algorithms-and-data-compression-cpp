cmake_minimum_required(VERSION 3.16)

project(algorithms_and_data_compression_cpp LANGUAGES CXX)

function(add_algorithm target source)
    add_executable(${target} ${source})
    target_compile_features(${target} PRIVATE cxx_std_17)

    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_algorithm(sorting 01-sorting/main.cpp)
add_algorithm(radix_sort 02-radix-sort/main.cpp)
add_algorithm(string_search 03-string-search/main.cpp)
add_algorithm(playfair_cipher 04-playfair-cipher/main.cpp)
add_algorithm(shannon_fano 05-shannon-fano/main.cpp)
add_algorithm(lzw 06-lzw/main.cpp)
