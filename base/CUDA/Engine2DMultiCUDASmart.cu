#include "Engine2DMultiCUDASmart.h"
#include "../util.hpp"
using namespace multicudasmart2D;


template <class T, class S, class M>
Engine2DMultiCUDASmart<T,S,M>::Engine2DMultiCUDASmart(Config * config, char* contextExecution) : Engine2D<T,S,M>(config, contextExecution)
{

}

template <class T, class S, class M>
void Engine2DMultiCUDASmart<T,S,M>::start()
{
    this->model->init(); //initRegion(regionCurr);

    cudaMalloc((void**)&d_model, sizeof(M)); 
    cudaMemcpy(d_model, this->model, sizeof(M), cudaMemcpyHostToDevice);
   
	((S*)this->space)->init(d_model);
 
    int percPrec=0;
    double sommaTime = 0;
    cout << " nsteps " << this->nsteps<< endl;

    //SCAMBIO BORDI E SWAP INIZIALE!!!
    // ((S*)this->space)->updateBorders();

    // double cl_time_transitionFunctionCUDA = 0;
    util::Timer cl_timer_outside;
    for (int step = 0; step < this->nsteps; ++step)
    {
		this->space->setStepCorrente(step);
        this->space->startStep(step); 
        if(((S*)this->space)->myrank == 0)
        {
            int perc = step*100/this->nsteps;
            if (perc>percPrec){
                percPrec = perc;
                cout << perc << "% \n";
            }
        }
		((S*)this->space)->transitionFunction(d_model, step);
    }
    // printf("cl_time_transitionFunctionCUDA : %lf [ns]\n", cl_time_transitionFunctionCUDA); 
    double cl_timer_outside_ = static_cast<double>(cl_timer_outside.getTimeMilliseconds()) / 1000.0;
    printf("Elapsed time loop: %lf [s]\n", cl_timer_outside_);
    cudaFree(d_model);

}



