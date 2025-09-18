#ifndef ENGINELB_CPP
#define ENGINELB_CPP

#include <iostream>
#include <mpi.h>
#include <sys/time.h>
#include "Engine2DMPILB.h"

using namespace std;

template <class T, class S, class M>
Engine2DMPILB<T,S,M>::Engine2DMPILB(Config * config, char* executionContext)
{
    cout << "Engine2DMPILB start " << endl;

    this->executionContext = executionContext;
    ConfigCategory* generalContext = config->getConfigCategory("GENERAL");
    ConfigCategory* executionContextMPI2DLB = config->getConfigCategory("LOAD_BALANCING");
    this->nsteps = (intptr_t)generalContext->getConfigParameter("number_steps")->getValue();
    cout << "this->nsteps " << this->nsteps << endl;
    this->stepLB = (intptr_t)executionContextMPI2DLB->getConfigParameter("stepLB")->getValue();
    cout << "this->stepLB " << this->stepLB << endl;
    this->firstLB = (intptr_t)executionContextMPI2DLB->getConfigParameter("firstLB")->getValue();
    cout << "this->firstLB " << this->firstLB << endl;

}

template <class T, class S, class M>
long long Engine2DMPILB<T,S,M>::currTimestamp() {
    struct timeval te; 
    gettimeofday(&te, NULL); // get current time
    long long milliseconds = te.tv_sec*1000LL + te.tv_usec/1000; // calculate milliseconds
    // printf("milliseconds: %lld\n", milliseconds);
    return milliseconds;
}

template <class T, class S, class M>
void Engine2DMPILB<T,S,M>::start()
{

    int rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    // Inizializzo il modello
    model->init(); //initRegion(regionCurr);
    model->endStep(-1);
    // Count della percentuale
    int percPrec=0;
    firstLB = stepLB;
    // cout << "Stampo prima " << endl;
    // space->startStepLB(1000, true, true);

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
        

        // cout << step  << endl;
		// Setto lo step nello spazio di evoluzione dell'automa cellulare
        space->setStepCorrente(step);
       
        // quando fare il load balance

        bool loadBalance = (step >= firstLB) && ((step-firstLB) % (stepLB) == 0);
        bool beforeloadBalance = (step+1 >= firstLB) && (((step+1)-firstLB) % (stepLB) == 0);
        
        
        if (loadBalance ){
            cout <<rank <<  " loadBalance " << loadBalance<< " step " << step << " lastTime " << lastTime << endl; 
            ((Space2DMpiLB<T>*)space)->sendTime(lastTime);
            ((Space2DMpiLB<T>*)space)->receiveTime();
            lastTime = 0;
        }
        //loadBalance=false;
        ((Space2DMpiLB<T>*)space)->exchangeBorder(loadBalance);
        // space->sendBorder(loadBalance);
        // space->receiveBorder(loadBalance);
	
        ((Space2DMpiLB<T>*)space)->startStepLB(step, beforeloadBalance, loadBalance);
        //space->startStep(step);

        // Calcola il tempo ed esegue la funzione di transizione per il proprio range di coordinate
        

#ifdef PRECOPY       
        space->copyCurrToNext();        
#endif

        RangeCoord range = space->getRange();
        long long start = currTimestamp();
        for (int y = range.minY; y <= range.maxY; ++y)
            for (int x = range.minX; x <= range.maxX; ++x)
            {
#ifdef PRECOPY
                space->setXYCurrent(x, y);
#endif
			    model->transitionFunction(x,y);
		    }
        model->endStep(step);
        long long end = currTimestamp();

        int nLBs = ( step < firstLB ) ? 0 : ((step - firstLB)/stepLB + 1); 
        int max = firstLB + stepLB*(nLBs) ;
        int min = firstLB + stepLB*(nLBs) - loadWindowStepTime;
        if( step >= min && step < max )
        {
            lastTime += (long)(end-start);
            // cout << rank <<  " lastTime calculus  step " << step << " lastTime " << lastTime << endl; 
        }
            
       
        space->swap();
       
        
    }
}

#endif