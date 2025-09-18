#include "Engine2DPthreadsCond.h"

template <typename T, typename S, typename M>
Engine2DPthreadsCond<T, S, M>::Engine2DPthreadsCond()
{
    percPrec = 0;
}

template <typename T, typename S, typename M>
Engine2DPthreadsCond<T, S, M>::Engine2DPthreadsCond(Config * config, char* executionContext)
{
    this->executionContext = executionContext;
    ConfigCategory* generalContext = config->getConfigCategory("GENERAL");
    this->nsteps = (intptr_t)generalContext->getConfigParameter("number_steps")->getValue();
    percPrec = 0;
}

template <typename T, typename S, typename M>
Engine2DPthreadsCond<T, S, M>::~Engine2DPthreadsCond()
{
    if(cond != nullptr)
        delete cond;
}

template <typename T, typename S, typename M>
void Engine2DPthreadsCond<T, S, M>::setSpace(Space2D<T, S> *space)
{
    this->space = space;
    cond = new NeighborConditionMM(((S*)this->space)->getNThreadsX(), ((S*)this->space)->getNThreadsY());
}

template <typename T, typename S, typename M>
void *Engine2DPthreadsCond<T, S, M>::work(void *arg)
{
    data *myData = ((data*) (arg));
    unsigned myId = myData->id;
    

    Engine2DPthreadsCond *engine = myData->engine;

    S* spaceCopy = ((S*)engine->space)->copia();

    M* modelCopy = static_cast<M*>(malloc(sizeof(M)));
    memcpy(modelCopy, engine->model, sizeof(M));
    modelCopy->setSpace(spaceCopy);

    RangeCoord myRange = ((S*)engine->space)->getThreadRange(myId);

    auto start = std::chrono::steady_clock::now();
    
    for(unsigned step = 0; step < engine->nsteps; ++step){
        if(engine->cond == NULL)
            printf("engine->cond nullo  \n");
        engine->cond->checkNearTikets(myId);
        
        if(myId == 0){
            ((S*)engine->space)->setActualStep(step);
            ((S*)engine->space)->startStep(step);
            ((S*)engine->space)->swap();
            engine->updatePerc(step);
        }
        
        for (unsigned x = myRange.minX; x < myRange.maxX; x++)
        {
            for (unsigned y = myRange.minY; y < myRange.maxY; y++)
            {
                modelCopy->transitionFunction(x,y);
            }
        }
        
        spaceCopy->swap();

        engine->cond->takeNextTiket(myId);
    }

    auto end = chrono::steady_clock::now();
    auto elapsed = chrono::duration_cast<chrono::milliseconds>(end - start).count();
    printf("thread [%d] execution time --> %.3f seconds.\n", myId, (elapsed/(float)1000));

    free(modelCopy);
    delete spaceCopy;
    delete myData;
    return nullptr;
}

template <typename T, typename S, typename M>
void Engine2DPthreadsCond<T, S, M>::updatePerc(unsigned step)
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
inline void Engine2DPthreadsCond<T, S, M>::start()
{
    this->model->init();
    
    unsigned numThread = ((S*)this->space)->getNThreads();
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
