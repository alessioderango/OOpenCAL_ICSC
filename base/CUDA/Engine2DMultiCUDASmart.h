#ifndef ENGINE2DCUDASMART_H
#define ENGINE2DCUDASMART_H
#include "../Engine2D.h"

namespace multicudasmart2D
{

template <class T, class S, class M>
class Engine2DMultiCUDASmart : public Engine2D<T, S, M>
{
	public:
		Engine2DMultiCUDASmart(Config * config, char* contextExecution);
		M* d_model;//!<  the application model
    	int stepCorrente;

		void start();

};

}

#endif