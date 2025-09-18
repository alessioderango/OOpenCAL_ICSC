#ifndef ENGINE2DPTHREADSSMART_H
#define ENGINE2DPTHREADSSMART_H

#include <chrono>
#include <pthread.h>
#include "../Pthreads_conditions/NeighborConditionMM.h"


template <typename T, typename S, typename M>
class Engine2DPthreadsSmart{
    Space2D<T,S>  * space;//!<  the CA space
    Model2D<T,S,M>* model;//!<  the application model
    protected:
        int nsteps;
        char* executionContext;
        unsigned percPrec;
        //pthread_barrier_t barrier;
        NeighborConditionMM *cond = nullptr;

        void updatePerc(unsigned step);
        void applyTransitionToRange(M *model, RangeCoord range);

        static void* work(void *arg);
    public:
        Engine2DPthreadsSmart();
        Engine2DPthreadsSmart(Config * config, char* executionContext);
        ~Engine2DPthreadsSmart();

        void setSpace(Space2D<T,S> *space);
        void daa(RangeCoord daa, int chi){
            printf("io %d vado da [%d,%d] a [%d,%d]\n", chi, daa.minX, daa.minY, daa.maxX, daa.maxY);
        }

        void start();

    struct data{
        unsigned id;
        unsigned nSteps;
        Engine2DPthreadsSmart<T, S, M> *engine;
    };

            /*! \brief sets the space

    This function must be called during the setup phase in order to give acquaintance of the space to the engine 
    
      \param space the CA space
    */
    void setSpace(Space2DPthreads<T> *space)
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

};

#endif