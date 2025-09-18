#include <iostream>
#include <mpi.h>
#include <sys/time.h>
#include "Engine2DMPILBDSR.h"

using namespace std;

template <class T>
long long Engine2DMPILBDSR<T>::currTimestamp() {
    struct timeval te; 
    gettimeofday(&te, NULL); // get current time
    long long milliseconds = te.tv_sec*1000LL + te.tv_usec/1000; // calculate milliseconds
    // printf("milliseconds: %lld\n", milliseconds);
    return milliseconds;
}

template <class T>
void Engine2DMPILBDSR<T>::start()
{

    int rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    // Inizializzo il modello
    model->init(); //initRegion(regionCurr);
    
    // Count della percentuale
    int percPrec=0;

    double somma=0;
    int numLB=0;
    double lastTimeLB;
    double actualLB;
    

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
        bool loadBalance = ((step +1) % (stepLB) == 0);
        
        
        if (loadBalance){
            //cout << "loadBalance " << loadBalance<< " step " << step <<  endl; 
            double time_start2;
            double time_end2;
            time_start2 = MPI_Wtime();
            space->sendTime(lastTime);
            space->receiveTime();
            time_end2 = MPI_Wtime();
            somma+=time_end2-time_start2;
            numLB++;
           // printf("node %d - avg LB %f s \n", rank,somma/numLB);
            

            if(numLB%1==0)
            {
                space->sendTimeLB(time_end2-time_start2);
                space->receiveTimeLB(time_end2-time_start2, stepLB, rank);  
                MPI_Bcast(&stepLB, 1, MPI_INT, 0, MPI_COMM_WORLD);
                MPI_Barrier(MPI_COMM_WORLD);
            }
           // printf("node %d - stepLB %d \n", rank, stepLB);
           
            //exit(0);
           // cout << "node " << rank << " "<< time_end2-time_start2 << " s" << endl;
        }
        //loadBalance=false;
        space->exchangeBorder(loadBalance);
        // space->sendBorder(loadBalance);
        // space->receiveBorder(loadBalance);
	
        space->startStep(step);
        
        // Calcola il tempo ed esegue la funzione di transizione per il proprio range di coordinate
        long long start = currTimestamp();
#ifdef PRECOPY       
        space->copyCurrToNext();        
#endif
        RangeCoord range = space->getRange();
        for (int y = range.minY; y <= range.maxY; ++y)
            for (int x = range.minX; x <= range.maxX; ++x)
            {
#ifdef PRECOPY
                space->setXYCurrent(x, y);
#endif			
			    model->transitionFunction(x,y);
		    }
        long long end = currTimestamp();
        lastTime = (long)(end-start);
            
       
        space->swap();
       
        
    }
     printf("node %d - avg LB %f s \n", rank,somma/numLB);
}


