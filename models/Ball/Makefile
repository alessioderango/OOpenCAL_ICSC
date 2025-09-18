ifeq ($(MPI_LIB),)
$(error Please set MPI_LIB environmental variable)
endif

ifeq ($(MPI_INC),)
$(error Please set MPI_INC environmental variable)
endif

nx := $(shell cat Configuration.txt | grep number_node_x | sed -e 's/number_node_x=//')
ny := $(shell cat Configuration.txt | grep number_node_y | sed -e 's/number_node_y=//')
np := $(shell echo "$(nx)*$(ny)" | bc)
$(info Number of processes is ${np})

# Assign "-DNOOUTPUT" to OUT_TYPE when call make run to avoid creation of output files. For instance:
#   make cuda OUT_TYPE="-DNOOUTPUT"
#
OUT_TYPE=


help: 
	$(info Add OUT_TYPE="-DNOOUTPUT" to make when compile to avoid output file creation)
	$(info Example: make cuda OUT_TYPE="-DNOOUTPUT")

all: lb1 lb2 lb3 nolb 

smart:
	mpic++ ../../base/MPI/*.cpp ballMPISmart.cpp $(OUT_TYPE) -I../../base -o ball_mpismart

run_smart:
	mpirun --oversubscribe -np ${np} ./ball_mpismart Configuration.txt 


cuda:
	nvcc ballCUDA.cu -w -O3 -I../../base $(OUT_TYPE) -I$(MPI_INC) -IBall.h -L$(MPI_LIB) -lmpi -lmpi_cxx -o ball_cuda

run_cuda:
	mpirun -np 1 ./ball_cuda ConfigurationCUDA.txt 23334 23334 1000 10 


mpicuda:
	nvcc ballMPICUDA.cu -w -O3 -I../../base $(OUT_TYPE) -I$(MPI_INC) -IBall.h -L$(MPI_LIB) -lmpi -lmpi_cxx -o ball_mpi_cuda

run_mpicuda:
	mpirun -np ${np} ./ball_mpi_cuda ConfigurationMPICUDA.txt 23334 23334 1000 10 2


mpicuda_smart:
	nvcc ballMPICUDASmart.cu -w -O3 -I../../base $(OUT_TYPE) -I$(MPI_INC) -L$(MPI_LIB) -lmpi -lmpi_cxx -o ball_mpi_cuda_smart

run_mpicuda_smart:
	mpirun -np ${np} ./ball_mpi_cuda_smart ConfigurationMPICUDA.txt 23334 23334 1000 10 2


lb1:
	mpic++ ../../base/MPI/*.cpp ballMPILB1.cpp $(OUT_TYPE) -I../../base -o ball_lb1

run_lb1:
	mpirun --oversubscribe -np ${np} ./ball_lb1 100 1000 1 4 4


lb2:
	mpic++ ../../base/MPI/*.cpp ballMPILB2.cpp $(OUT_TYPE) -I../../base -o ball_lb2

run_lb2:
	mpirun --oversubscribe -np ${np} ./ball_lb2 100 1000 1 4 4


lb3:
	mpic++ ../../base/MPI/*.cpp ballMPILB3.cpp $(OUT_TYPE) -I../../base -o ball_lb3

run_lb3:
	mpirun --oversubscribe -np ${np} ./ball_lb3 100 1000 1 4 4


nolb:
	mpic++ ../../base/MPI/*.cpp ballMPINOLB.cpp $(OUT_TYPE) -I../../base -o ball_nolb

MPI2D:
	mpic++ ../../base/MPI/*.cpp ball_main.cpp $(OUT_TYPE) -I../../base -o ball_main

cuda_general:
	nvcc ball_main.cu -w -O3 -I../../base $(OUT_TYPE) -I$(MPI_INC) -IBall.h -L$(MPI_LIB) -lmpi -lmpi_cxx -o ball_main_cuda

run_cuda_general:
	mpirun -np ${np} ./ball_main_cuda 


run_MPI2D:
	mpirun --oversubscribe -np ${np} ./ball_main 

run_nolb:
	mpirun --oversubscribe -np ${np} ./ball_nolb 1000 1 4 4


clean:
	rm -rf Output/*
	rm -rf ball_*
