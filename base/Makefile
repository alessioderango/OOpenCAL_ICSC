ifeq ($(MPI_LIB),)
$(error Please set MPI_LIB environmental variable)
endif

ifeq ($(MPI_INC),)
$(error Please set MPI_INC environmental variable)
endif


# nx=0
# ny=0
# np=0
# $(info configuration_file = ${configuration_file})
# nx := $(shell cat ${configuration_file} | grep number_node_x | sed -e 's/number_node_x=//')
# $(info nx = ${nx})
# define calc_np
# 	nx := $(shell cat ${configuration_file} | grep number_node_x | sed -e 's/number_node_x=//')
# 	$(info cat ${configuration_file} | grep number_node_x | sed -e 's/number_node_x=//')
# 	ny := $(shell cat ${configuration_file} | grep number_node_y | sed -e 's/number_node_y=//')
# 	np := $(shell echo "$(nx)*$(ny)" | bc)
# 	$(info Number of processes is ${np})
# endef
# Assign "-DNOOUTPUT" to OUT_TYPE when call make run to avoid creation of output files. For instance:
#   make cuda OUT_TYPE="-DNOOUTPUT"
#
OUT_TYPE=

help: 
	$(info Add OUT_TYPE="-DNOOUTPUT" to make when compile to avoid output file creation)
	$(info Example: make cuda OUT_TYPE="-DNOOUTPUT")

all: CPU GPU 

CPU:
	$(info ciao ${executionContext}) 
	$(info ciao ${model_path}) 
	mpic++ MPI/*.cpp ${model_path}/main.cpp -w $(OUT_TYPE) -I. -I${model_path} -DMPI_DEFINED -o ${model_path}/${executionContext}

CPU_OPENMP:
	g++ -fopenmp ${model_path}/main.cpp SHARED/OpenMP/*.cpp -O3  -w $(OUT_TYPE) -I. -I${model_path}  -o ${model_path}/${executionContext}

CPU_THREADS:
	g++ ${model_path}/main.cpp SHARED/Pthreads/Pthreads_conditions/*.cpp -O3 -w $(OUT_TYPE) -I. -I${model_path} -lpthread -o ${model_path}/${executionContext}

run_CPU:
	@$(calc_np)
	cd ${model_path} && mpirun --oversubscribe -np ${np} ./${executionContext} ${configuration_file}

run_CPU_THREADS:
	@$(calc_np)
	cd ${model_path} && ./${executionContext} ${configuration_file}

GPU:
	nvcc ${model_path}/main.cu -w -O3 -I. $(OUT_TYPE) -I$(MPI_INC) -IBall.h -L$(MPI_LIB) -lmpi -DMPI_DEFINED -o ${model_path}/${executionContext}

run_GPU:
	@$(calc_np)
	cd ${model_path} && mpirun --oversubscribe -np ${np} ./${executionContext} ${configuration_file}

clean:
	rm -rf ${model_path}/Output/*
	rm -rf ${model_path}/cpu_exec
	rm -rf ${model_path}/gpu_exec
