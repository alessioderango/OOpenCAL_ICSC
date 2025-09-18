#include "Engine2DPthreads.h"

typedef void * (*THREADFUNCPTR)(void *);

template <class T, class S, class M>
Engine2DPthreads<T,S,M>::Engine2DPthreads(Config * config, char* executionContext)
{
    this->executionContext = executionContext;
    ConfigCategory* generalContext = config->getConfigCategory("GENERAL");
    this->nsteps = (intptr_t)generalContext->getConfigParameter("number_steps")->getValue();

    percPrec = 0;
}

template <typename T, typename S, typename M>
Engine2DPthreads<T, S, M>::Engine2DPthreads()
{
    percPrec = 0;

}

template <typename T, typename S, typename M>
Engine2DPthreads<T, S, M>::~Engine2DPthreads()
{
    pthread_barrier_destroy(&barrier);
}

template <typename T, typename S, typename M>
void *Engine2DPthreads<T, S, M>::work(void *arg)
{
    data *myData = ((data*) (arg));
    unsigned myId = myData->id;
    Engine2DPthreads *engine = myData->engine;

    RangeCoord myRange = ((S*)engine->space)->getThreadRange(myId);
    struct timeval t0, t1, dt;

    
    auto start = std::chrono::steady_clock::now();

    for(unsigned step = 0; step < engine->nsteps; ++step){
        
        if(myId == 0){
            ((S*)engine->space)->setActualStep(step);
            ((S*)engine->space)->startStep(step);;
            
            engine->updatePerc(step);
        }
        
        for (unsigned x = myRange.minX; x < myRange.maxX; x++)
        {
            for (unsigned y = myRange.minY; y < myRange.maxY; y++)
            {
                engine->model->transitionFunction(x,y);
            }
        }
        engine->waitAtBarrier();

        if(myId == 0)
            ((S*)engine->space)->swap();

        engine->waitAtBarrier();
    }

    auto end = chrono::steady_clock::now();
    auto elapsed = chrono::duration_cast<chrono::milliseconds>(end - start).count();
    printf("thread [%d] execution time --> %.3f seconds.\n", myId, (elapsed/(float)1000));

    delete myData;
    return nullptr;
}

template <typename T, typename S, typename M>
void Engine2DPthreads<T, S, M>::updatePerc(unsigned step)
{
    
    // Stabilisco la percentuale in case al numero di steps
    unsigned perc = step*100/this->nsteps;
    // Aggiorno e stampo la percentuale corrente
    if (perc>percPrec){
        percPrec = perc;
        printf("%d %% \n", percPrec);
    }
}

template <typename T, typename S, typename M>
void Engine2DPthreads<T, S, M>::waitAtBarrier()
{
    pthread_barrier_wait(&barrier);
}

template <typename T, typename S, typename M>
inline void Engine2DPthreads<T, S, M>::start()
{
    
    this->model->init();
    unsigned numThread = ((S*)this->space)->getNThreads();
    
    pthread_barrier_init(&barrier, nullptr, numThread);
    pthread_t workers[numThread];

    for(unsigned i = 0; i < numThread; ++i){
        data* d = new data;
        d->engine = this;
        d->id = i;
        d->nSteps = this->nsteps;

        int err = pthread_create(&workers[i], nullptr, work, d);

        if (err)
            std::cout << "Thread creation failed : " << strerror(err);
    }

    for(auto worker : workers)
        pthread_join(worker, nullptr);
    
}
