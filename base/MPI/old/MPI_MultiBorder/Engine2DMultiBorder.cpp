#include <iostream>
#include <mpi.h>
#include "Engine2DMultiBorder.h"
using namespace std;
template <class T>
void Engine2DMultiBorder<T>::start()
{

	model->init(); //initRegion(regionCurr);

	//RangeCoord range = space->getRange();
	// int myrank;
	// MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
	// cout << "nodo-->" << myrank << " minX=" << range.minX << " maxX=" << range.maxX << " minY=" << range.minY << " maxY=" << range.maxY << endl;
	// cout << "nsteps-->" << nsteps << endl;

	int numBorders = space->getNumBorders();

	for (int step = 0; step <= nsteps; ++step)
	{
		space->setStepCorrente(step);	
		  
		int i = step % numBorders;
		if(i == 0)
			space->startStep(step); //updateBorders();


		space->visualizza(step);
#ifdef PRECOPY       
        space->copyCurrToNext();        
#endif
		RangeCoord range = space->getRange(i);
		for (int x = range.minX; x <= range.maxX; ++x)
			for (int y = range.minY; y <= range.maxY; ++y)
			{
#ifdef PRECOPY
                space->setXYCurrent(x, y);
#endif
				model->transitionFunction(x,y);//transitionFunction(x, y);
			}

		space->swap(); 
	}
}
