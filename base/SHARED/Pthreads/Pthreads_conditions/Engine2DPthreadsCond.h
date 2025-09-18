#ifndef ENGINE2DPTHREADSCOND_H
#define ENGINE2DPTHREADSCOND_H

#include <pthread.h>
#include <chrono>
#include "NeighborConditionMM.h"
#include "../../../Space2D.h"
#include "../../../Model2D.h"
#include "../Space2DPthreads.h"

template <typename T, typename S, typename M>
class Engine2DPthreadsCond
{
    Space2D<T,S>  * space;//!<  the CA space
    Model2D<T,S,M>* model;//!<  the application model

    private:
        int nsteps;
        char* executionContext;
        NeighborConditionMM *cond = nullptr;

    protected:
        unsigned percPrec;

        void updatePerc(unsigned step);

        static void* work(void *arg);
    public:
        Engine2DPthreadsCond();
        Engine2DPthreadsCond(Config * config, char* executionContext);
        ~Engine2DPthreadsCond();

        void setSpace(Space2D<T,S> *space);

        void start();

    struct data{
        unsigned id;
        unsigned nSteps;
        Engine2DPthreadsCond<T, S, M> *engine;
    };


    /*! \brief sets the application model
    
      This function must be called during the setup phase in order to give acquaintance of the application model to the engine 
    
      \param model the application model
    */
    void setModel(Model2D<T,S,M> *model)
    {
        this->model = model;
    }

};

#endif