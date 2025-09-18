#ifndef SPACE2DMPIMULTIBORDER_H
#define SPACE2DMPIMULTIBORDER_H

#include <iostream>
#include <mpi.h>
#include "../Space2DMpi.h"


/*!
class for a two-dimensional CA space when the MPI technology is adopted
*/
template <class T>
class Space2DMpiMultiBorder : public Space2DMpi<T>
{
	
	protected:
		int numBorders;
		
	public:
		Space2DMpiMultiBorder(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, int numBorders, char* outputFileName);
		
		RangeCoord getRange(int i);
		
		void visualizza(int step){
#ifndef NOOUTPUT
			if(this->visualize())
				this->stampa(step);
#endif
		}
		
		void startStep(int step){
			this->updateBorders();
		}
		
		int getNumBorders();
};

#endif
