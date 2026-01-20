#include <iostream>
#include <fmt/core.h>
#include <mpi.h>

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int nprocs;
    int rank;

    // -ranks: identificador unico de cada proceso
    MPI_Comm_size(MPI_COMM_WORLD, &nprocs);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    // -version que se usa de mpi
    int version, subversion;
    MPI_Get_version(&version, &subversion); //todas las funciones de MPI inician con eso

    if (rank==0)
    {
        fmt::println("MPI version {}.{}",version, subversion);
        fmt::println("Number of processes: {}", nprocs);
    }

    fmt::println("RANK_{} de {} proceso", rank, nprocs);

    std::cout.flush();
    
    // while (1<2)
    // {
    // }
    
    MPI_Finalize();
    return 0;
}