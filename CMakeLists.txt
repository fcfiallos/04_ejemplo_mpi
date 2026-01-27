cmake_minimum_required(VERSION 3.16)

project(ejemploMPI)

find_package(fmt CONFIG REQUIRED)
#find_package(SFML COMPONENTS Network Graphics Window Audio System CONFIG REQUIRED)

#config MPI
set(MPI_ROOT "c:/oneAPI/mpi/latest")
set(MPI_INCLUDE "${MPI_ROOT}/include")
set(MPI_LIB "${MPI_ROOT}/lib")

include_directories(${MPI_INCLUDE})
# tenemos ddentro de esa carpeta extandar , estandar de c

add_executable(ejemploMPI main.cpp)

target_link_libraries(ejemploMPI PRIVATE 
    fmt::fmt
    ${MPI_LIB}/impi.lib) # errores en el .h si no encuentra esa configuracion

add_executable(matrices_mult matrices_mult.cpp)

target_link_libraries(matrices_mult PRIVATE 
    fmt::fmt
    ${MPI_LIB}/impi.lib) # errores en el .h si no encuentra esa configuracion

add_executable(practica_p_p matrices_mult_punto_punto.cpp)

target_link_libraries(practica_p_p PRIVATE 
    fmt::fmt
    ${MPI_LIB}/impi.lib)
