#ifndef ENGINE2DCUDA_H
#define ENGINE2DCUDA_H
#include "../Engine2D.h"

namespace cuda2D
{

template <class T, class S, class M>
class Engine2DCUDA : public Engine2D<T, S, M>
{
	public:
		Engine2DCUDA(Config * config, char* contextExecution);

		M* d_model;//!<  the application model
    	int stepCorrente;

		void start();
};

}

#endif