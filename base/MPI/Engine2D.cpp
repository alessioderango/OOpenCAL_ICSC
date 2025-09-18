#include <iostream>
#include <mpi.h>
#include <stdint.h>
#include "../Engine2D.h"
using namespace std;


template <class T, class S, class M>
Engine2D<T,S,M>::Engine2D(Config * config, char* executionContext)
{
    this->executionContext = executionContext;
    ConfigCategory* generalContext = config->getConfigCategory("GENERAL");
    this->nsteps = (intptr_t)generalContext->getConfigParameter("number_steps")->getValue();
}

template <class T, class S, class M>
void Engine2D<T,S,M>::start()
{
    int rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    model->init(); //initRegion(regionCurr);
    model->endStep(-1);
    int percPrec=0;
    double sommaTime = 0;
    double time_start2;
    double time_end2;
    cout << " nsteps " << nsteps<< endl;
    for (int step = 0; step < nsteps; ++step)
    {
		space->setStepCorrente(step);
        space->startStep(step); //updateBorders();
        if (rank==0){
            // Stabilisco la percentuale in case al numero di steps
            int perc = step*100/nsteps;
            // Aggiorno e stampo la percentuale corrente
            if (perc>percPrec){
                percPrec = perc;
		//fflush(stdout);
		//printf("%d%\r",perc);
                cout << perc << "% \n";
            }
        }

    	time_start2 = MPI_Wtime();
     
        space->copyCurrToNext();        
	    RangeCoord range = space->getRange();
        for (int y = range.minY; y <= range.maxY; ++y)
            for (int x = range.minX; x <= range.maxX; ++x)
            {
                space->setXYCurrent(x, y);
                model->transitionFunction(x,y);//transitionFunction(x, y);
                model->reducerUpdate(x,y,space->getCell(x,y));
            }
        model->endStep(step);
	    time_end2 = MPI_Wtime();
        sommaTime+=time_end2-time_start2;    
       
        space->swap();
       
        
    }
    cout<< rank <<"somma tempo cicli --> "<< sommaTime<<"\n";

}

//#include "../Models/Life/Parameter.h"
//#include "../Models/SciddicaT/Parameter.h"
//template class Engine2D<Parameter>;
