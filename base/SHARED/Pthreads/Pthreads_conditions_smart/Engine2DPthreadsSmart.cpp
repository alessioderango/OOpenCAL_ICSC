#include "Engine2DPthreadsSmart.h"

template <typename T, typename S, typename M>
Engine2DPthreadsSmart<T, S, M>::Engine2DPthreadsSmart()
{

    percPrec = 0;
}

template <typename T, typename S, typename M>
Engine2DPthreadsSmart<T, S, M>::Engine2DPthreadsSmart(Config * config, char* executionContext)
{
    this->executionContext = executionContext;
    ConfigCategory* generalContext = config->getConfigCategory("GENERAL");
    this->nsteps = (intptr_t)generalContext->getConfigParameter("number_steps")->getValue();
    percPrec = 0;
}

template <typename T, typename S, typename M>
Engine2DPthreadsSmart<T, S, M>::~Engine2DPthreadsSmart()
{
    //pthread_barrier_destroy(&barrier);
    if(cond != nullptr)
        delete cond;
}

template <typename T, typename S, typename M>
void Engine2DPthreadsSmart<T, S, M>::setSpace(Space2D<T, S> *space)
{
    this->space = space;
    cond = new NeighborConditionMM(((S*)this->space)->getNThreadsX(), ((S*)this->space)->getNThreadsY());
}

template <typename T, typename S, typename M>
void *Engine2DPthreadsSmart<T, S, M>::work(void *arg)
{


    data *myData = ((data*) (arg));
    unsigned myId = myData->id;
    Engine2DPthreadsSmart *engine = myData->engine;

    S* spaceCopy = ((S*)engine->space)->copia();
    M* modelCopy = static_cast<M*>(malloc(sizeof(M)));
    memcpy(modelCopy, engine->model, sizeof(M));
    modelCopy->setSpace(spaceCopy);

    RangeCoord tot = (((S*)engine->space)->getThreadSpaceInfo(myId)).totTS;
    RangeCoord inner = (((S*)engine->space)->getThreadSpaceInfo(myId)).innerTS;

    RangeCoord borderN = (((S*)engine->space)->getThreadSpaceInfo(myId)).borders[ThreadSpaceInfo::Borders::N];
    RangeCoord borderS = (((S*)engine->space)->getThreadSpaceInfo(myId)).borders[ThreadSpaceInfo::Borders::S];
    RangeCoord borderE = (((S*)engine->space)->getThreadSpaceInfo(myId)).borders[ThreadSpaceInfo::Borders::E];
    RangeCoord borderW = (((S*)engine->space)->getThreadSpaceInfo(myId)).borders[ThreadSpaceInfo::Borders::W];

    auto start = std::chrono::steady_clock::now();

    for(unsigned step = 0; step < engine->nsteps; ++step){

        engine->applyTransitionToRange(modelCopy, inner);

        engine->cond->checkNearTikets(myId);
        
        //pthread_barrier_wait(&engine->barrier);

        if(myId == 0){
            ((S*)engine->space)->setActualStep(step);
            ((S*)engine->space)->startStep(step);
            ((S*)engine->space)->swap();
            engine->updatePerc(step);
        }

        engine->applyTransitionToRange(modelCopy, borderN);
        engine->applyTransitionToRange(modelCopy, borderS);
        engine->applyTransitionToRange(modelCopy, borderE);
        engine->applyTransitionToRange(modelCopy, borderW);

        spaceCopy->swap();

        engine->cond->takeNextTiket(myId);
    }

    auto end = chrono::steady_clock::now();
    auto elapsed = chrono::duration_cast<chrono::milliseconds>(end - start).count();
    printf("thread [%d] execution time --> %.3f seconds.\n", myId, (elapsed/(float)1000));

    // free(modelCopy);
    // delete spaceCopy;
    delete myData;
    return nullptr;
}

template <typename T, typename S, typename M>
void Engine2DPthreadsSmart<T, S, M>::updatePerc(unsigned step)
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
void Engine2DPthreadsSmart<T, S, M>::applyTransitionToRange(M *model, RangeCoord range)
{
    for (unsigned x = range.minX; x < range.maxX; x++)
    {
        for (unsigned y = range.minY; y < range.maxY; y++)
        {
            model->transitionFunction(x,y);
        }
    }
}

template <typename T, typename S, typename M>
inline void Engine2DPthreadsSmart<T, S, M>::start()
{   
    this->model->init();

    unsigned numThread = ((S*)this->space)->getNThreads();
    //pthread_barrier_init(&barrier, nullptr, numThread);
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
