#include <iostream>
#include <mpi.h>
#include <sys/time.h>
#include "Engine2DMPILB.h"

using namespace std;

template <class T>
long long Engine2DMPILB<T>::currTimestamp() {
    struct timeval te; 
    gettimeofday(&te, NULL); // get current time
    long long milliseconds = te.tv_sec*1000LL + te.tv_usec/1000; // calculate milliseconds
    // printf("milliseconds: %lld\n", milliseconds);
    return milliseconds;
}

template <class T>
void Engine2DMPILB<T>::start()
{

    model->init(); //initRegion(regionCurr);
    
    for (int step = 0; step <= nsteps; ++step)
    {
        // cout << "start step -->" << step << endl;
		space->setStepCorrente(step);
       
        bool loadBalance = ((step +1) % 14 == 0);
        if (loadBalance){
            space->sendTime(lastTime);
            space->receiveTime();
        }
        //loadBalance=false;
        space->sendBorder(loadBalance);
        space->receiveBorder(loadBalance);
	
        space->startStep(step);

        long long start = currTimestamp();
#ifdef PRECOPY       
        space->copyCurrToNext();        
#endif
        RangeCoord range = space->getRange();
        for (int x = range.minX; x <= range.maxX; ++x)
            for (int y = range.minY; y <= range.maxY; ++y)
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

    
}


