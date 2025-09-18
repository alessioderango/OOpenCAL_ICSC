#include <iostream>
#include <mpi.h>
#include "Engine2DSmart.h"

using namespace std;


template <class T, class S, class M>
Engine2DSmart<T,S,M>::Engine2DSmart(Config * config, char* executionContext)
{
    cout << "Engine2DSmart start " << endl;

    this->executionContext = executionContext;
    ConfigCategory* generalContext = config->getConfigCategory("GENERAL");
    this->nsteps = (intptr_t)generalContext->getConfigParameter("number_steps")->getValue();
    cout << "this->nsteps " << this->nsteps << endl;

}

template <class T, class S, class M>
void Engine2DSmart<T,S,M>::start()
{
    int rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    model->init(); //initRegion(regionCurr);
    model->endStep(-1);
    SetCoords* inner = ((Space2DMpiSmart<T>*) space)->getInnerSet();
    SetCoords* outer = ((Space2DMpiSmart<T>*) space)->getOuterSet();
    int percPrec=0;
    for (int step = 0; step <= nsteps; ++step)
    {

        if (rank==0){
            // Stabilisco la percentuale in case al numero di steps
            
            int perc = step*100/nsteps;
            // Aggiorno e stampo la percentuale corrente
            if (perc>percPrec){
                percPrec = perc;
                cout << perc << "%" << endl;
            }
        }

        space->setStepCorrente(step);
        space->startStep(step); 

#ifdef PRECOPY       
        space->copyCurrToNext();        
#endif
        ((Space2DMpiSmart<T>*) space)->sendBorder();

        inner->reset();
        
        while(inner->hasNextCoord())
        {
            Coord2D c = inner->nextCoord();
#ifdef PRECOPY
            space->setXYCurrent(c.x, c.y);
#endif
            model->transitionFunction(c.x, c.y);
        }  
        ((Space2DMpiSmart<T>*) space)->receiveBorder();

        outer->reset();
        
        while(outer->hasNextCoord())
        {
            Coord2D c = outer->nextCoord();
            //cout << "(" << c.x << "," << c.y << ")" << endl;
#ifdef PRECOPY
            space->setXYCurrent(c.x, c.y);
#endif
            model->transitionFunction(c.x, c.y);
        }  
        model->endStep(step);
        
        space->swap();
    }
}

// #include "../../Models/SciddicaT/Parameter.h"
// template class Engine2DSmart<Parameter>;
