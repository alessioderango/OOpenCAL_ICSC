#include "Config.h"
#include <unistd.h>



//#ifdef MPI_VERSION
//#ifdef OPEN_MPI
#ifdef MPI_DEFINED
#include <MPI/Engine2D.cpp>
#include <MPI/Space2DMpi.cpp>
#include <MPI/MPI_LB/Engine2DMPILB.cpp>
#include <MPI/MPI_LB/Space2DMpiLB.cpp>
#include <MPI/MPI_LB/Space2DMpiLB2.h>
#include <MPI/MPI_LB/Space2DMpiLB3.cpp>
#include <MPI/MPI_Smart/Space2DMpiSmart.cpp>
#include <MPI/MPI_Smart/Engine2DSmart.cpp>
#endif

#include <SHARED/Pthreads/Space2DPthreads.cpp>
#include <SHARED/Pthreads/Engine2DPthreads.cpp>

#include <SHARED/Pthreads/Pthreads_conditions/Engine2DPthreadsCond.cpp>

#include <SHARED/Pthreads/Pthreads_conditions_smart/Space2DPthreadsSmart.cpp>
#include <SHARED/Pthreads/Pthreads_conditions_smart/Engine2DPthreadsSmart.cpp>

#include <SHARED/Pthreads/Pthreads_chunk/Space2DPthreadsPool.cpp>
#include <SHARED/Pthreads/Pthreads_chunk/Engine2DPthreadsPool.cpp>

#include <SHARED/OpenMP/Space2DOpenMP.cpp>
#include <SHARED/OpenMP/Engine2DOpenMP.cpp>

#define PATH_MAX 1024

#ifdef __CUDACC__
//#ifdef CUDA_DEFINED

#include <CUDA/Space2DCUDA.cu>
#include <CUDA/Engine2DCUDA.cu>

#include <CUDA/Space2DMultiCUDA.cu>
#include <CUDA/Engine2DMultiCUDA.cu>

#include <CUDA/Space2DMultiCUDASmart.cu>
#include <CUDA/Engine2DMultiCUDASmart.cu>

#endif

#include "util.hpp"

#define SPACE(MPI2D)  Space2DMpi
#define ENGINE(MPI2D) Engine2DMpi
#define FATHER(MPI2D) Space2DMpi

#define SPACE(MPILB2D) Space2DMpi
#define ENGINE(MPI2D) Engine2DMpi
#define FATHER(MPI2D) 

#define MPI2D(MODEL, CELL, PATH) start<MODEL<Space2DMpi<CELL>>, Space2DMpi<CELL>, Engine2D<CELL, Space2DMpi<CELL>, MODEL<Space2DMpi<CELL>>>>("MPI2D", PATH);
#define MPI2DLB(MODEL, CELL, PATH) start<MODEL<Space2DMpi<CELL>>, Space2DMpiLB<CELL>, Engine2DMPILB<CELL, Space2DMpi<CELL>, MODEL<Space2DMpi<CELL>>>>("MPI2DLB", PATH);
#define MPI2DLB2DNaive(MODEL, CELL, PATH) start<MODEL<Space2DMpi<CELL>>, Space2DMpiLB2<CELL>, Engine2DMPILB<CELL, Space2DMpi<CELL>, MODEL<Space2DMpi<CELL>>>>("MPI2DLB2DNaive", PATH);
#define MPI2DLB2DHierarchical(MODEL, CELL, PATH) start<MODEL<Space2DMpi<CELL>>, Space2DMpiLB3<CELL>, Engine2DMPILB<CELL, Space2DMpi<CELL>, MODEL<Space2DMpi<CELL>>>>("MPI2DLB2DHierarchical", PATH);
#define MPI2DSmart(MODEL, CELL, PATH) start<MODEL<Space2DMpi<CELL>>, Space2DMpiSmart<CELL>, Engine2DSmart<CELL, Space2DMpi<CELL>, MODEL<Space2DMpi<CELL>>>>("MPI2DSmart", PATH);

#define OPENMP2D(MODEL, CELL, PATH) start<MODEL<Space2DOpenMP<CELL>>, Space2DOpenMP<CELL>, Engine2DOpenMP<CELL, Space2DOpenMP<CELL>, MODEL<Space2DOpenMP<CELL>>>>("THREADS2D", PATH);

#define THREADS2D(MODEL, CELL, PATH) start<MODEL<Space2DPthreads<CELL>>, Space2DPthreads<CELL>, Engine2DPthreads<CELL, Space2DPthreads<CELL>, MODEL<Space2DPthreads<CELL>>>>("THREADS2D", PATH);

#define THREADS2DSMART(MODEL, CELL, PATH) start<MODEL<Space2DPthreadsSmart<CELL>>, Space2DPthreadsSmart<CELL>, Engine2DPthreadsSmart<CELL, Space2DPthreadsSmart<CELL>, MODEL<Space2DPthreadsSmart<CELL>>>>("THREADS2DSMART", PATH);

#define THREADS2DCOND(MODEL, CELL, PATH) start<MODEL<Space2DPthreads<CELL>>, Space2DPthreads<CELL>, Engine2DPthreadsCond<CELL, Space2DPthreads<CELL>, MODEL<Space2DPthreads<CELL>>>>("THREADS2DCOND", PATH);

#define THREADS2DPOOL(MODEL, CELL, PATH) start<MODEL<Space2DPthreadsPool<CELL>>, Space2DPthreadsPool<CELL>, Engine2DPthreadsPool<CELL, Space2DPthreadsPool<CELL>, MODEL<Space2DPthreadsPool<CELL>>>>("THREADS2DPOOL", PATH);

#define CUDA2D(MODEL, CELL, PATH) start<MODEL<cuda2D::Space2DCUDA<CELL>>, cuda2D::Space2DCUDA<CELL>, Engine2DCUDA<CELL, cuda2D::Space2DCUDA<CELL>, MODEL<Space2DCUDA<CELL>>>>("MULTICUDA2D", PATH);

#define MULTICUDA2D(MODEL, CELL, PATH) start<MODEL<multicuda2D::Space2DMultiCUDA<CELL>>, multicuda2D::Space2DMultiCUDA<CELL>, Engine2DMultiCUDA<CELL, multicuda2D::Space2DMultiCUDA<CELL>, MODEL<Space2DMultiCUDA<CELL>>>>("MULTICUDA2D", PATH);

#define MULTICUDASMART2D(MODEL, CELL, PATH) start<MODEL<multicudasmart2D::Space2DMultiCUDASmart<CELL>>, multicudasmart2D::Space2DMultiCUDASmart<CELL>, Engine2DMultiCUDASmart<CELL, multicudasmart2D::Space2DMultiCUDASmart<CELL>, MODEL<Space2DMultiCUDASmart<CELL>>>>("MULTICUDA2D", PATH);

template <class MODEL, class SPACE, class ENGINE>
void start(char* executionContext, char * configurationPath)
{
	char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
       printf("Current working dir: %s\n", cwd);
    } else {
       perror("getcwd() error");
    }
	strcat(cwd, "/");
	strcat(cwd, configurationPath);
	printf("Current working dir modified: %s\n", cwd);
    
	Config config(configurationPath);
	config.readConfigFile();

	cout << " Main check number_of_columns " << (intptr_t)config.getConfigCategory("GENERAL")->getConfigParameter("number_of_columns")->getValue() << endl;

	printf("%s", executionContext);
	printf("Define Space\n");
    SPACE spaceMPI(&config, executionContext);
	printf("Define Model\n");
    MODEL model;
	printf("Define Engine\n");
	ENGINE engineMPI(&config, executionContext);

    engineMPI.setModel(&model);
    engineMPI.setSpace(&spaceMPI);
    model.setSpace(&spaceMPI);
	
	util::Timer cl_timer;
    engineMPI.start();
	printf("Starting simulation...\n");
	model.finalize();
    double cl_time = static_cast<double>(cl_timer.getTimeMilliseconds()) / 1000.0;
    printf("Elapsed time: %lf [s]\n", cl_time);

}

/*
int main()
{
    Config config("Configuration.txt");
    //config.writeConfigFile();
	config.readConfigFile();
	config.setConfiguration_path("Configuration2.txt");
	config.getExecutionContext("general")->setConfigParameterValue("number_of_rows", "18");
	config.writeConfigFile();
}*/