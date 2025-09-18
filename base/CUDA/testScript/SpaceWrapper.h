#ifndef SPACEWRAPPER_H
#define SPACEWRAPPER_H
#include <iostream>
using namespace std;

template <class T, class S>
class SpaceWrapper
{
  public:
    S *space;//!< the CA space

	SpaceWrapper(S *_space){
		space = _space;
	}

    __host__ __device__ T& getCell(int x, int y)
    {
        return ((S*)space)->S::getCell(x,y);
    }    

    __device__ void setCell(int x, int y, const T &value)
	{
		((S*)space)->S::setCell(x,y, value);
	}

    void initCell(int x, int y, const T &value)
	{
		((S*)space)->S::initCell(x,y, value);
	}

};

#endif
