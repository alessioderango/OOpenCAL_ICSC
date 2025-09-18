#ifndef ENGINE2DMULTICUDA_H
#define ENGINE2DMULTICUDA_H
#include "../Engine2D.h"

namespace multicuda2D
{

template <class T, class S, class M>
class Engine2DMultiCUDA : public Engine2D<T, S, M>
{
	public:
		Engine2DMultiCUDA(Config * config, char* contextExecution);

		M* d_model;//!<  the application model
    	int stepCorrente;

		void start();

};

}

#endif