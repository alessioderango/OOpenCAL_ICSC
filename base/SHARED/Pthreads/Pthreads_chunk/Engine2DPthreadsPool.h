#ifndef ENGINE2DPTHREADSPOOL_H
#define ENGINE2DPTHREADSPOOL_H


#include "./Space2DPthreadsPool.h"
#include <pthread.h>
#include <chrono>



template <typename T, typename S, typename M>
class Engine2DPthreadsPool 
{
    Space2D<T,S>  * space;//!<  the CA space
    Model2D<T,S,M>* model;//!<  the application model
protected:
    unsigned percPrec;
    pthread_barrier_t barrier;
    pthread_mutex_t mutex;
    int nChunk;
    int chunkSize;
    void updatePerc(unsigned step);
    void waitAtBarrier();

    static void* work(void *arg);

public:
    Engine2DPthreadsPool();
    Engine2DPthreadsPool(Config * config, char* executionContext);

    ~Engine2DPthreadsPool();

    void start();

    struct data{
        unsigned id;
        unsigned nSteps;
        Engine2DPthreadsPool<T, S, M> *engine;
    };

    int nsteps;
    char* executionContext;

        /*! \brief sets the space

    This function must be called during the setup phase in order to give acquaintance of the space to the engine 
    
      \param space the CA space
    */
    void setSpace(Space2DPthreadsPool<T> *space)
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