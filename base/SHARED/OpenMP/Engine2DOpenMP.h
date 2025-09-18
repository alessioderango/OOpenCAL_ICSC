#ifndef ENGINE2DOPENMP_H
#define ENGINE2DOPENMP_H

#include <omp.h>
#include <time.h>
#include "./Space2DOpenMP.h"
#include "../../Engine2D.h"

template <typename T, typename S, typename M>
class Engine2DOpenMP
{
    Space2D<T,S>  * space;//!<  the CA space
    Model2D<T,S,M>* model;//!<  the application model

private:
    int nsteps;
    char* executionContext;
    unsigned percPrec;
    
    void updatePerc(unsigned step);
public:
    Engine2DOpenMP(Config * config, char* executionContext);
    Engine2DOpenMP();
    ~Engine2DOpenMP(){}

            /*! \brief sets the space

    This function must be called during the setup phase in order to give acquaintance of the space to the engine 
    
      \param space the CA space
    */
    void setSpace(Space2DOpenMP<T> *space)
    {
        this->space = space;
    }

    /*! \brief sets the application model
    
      This function must be called during the setup phase in order to give acquaintance of the application model to the engine 
    
      \param model the application model
    */
    void setModel(Model2D<T,S,M> *model)
    {
        this->model = model;
    }

    void start();
};

#endif