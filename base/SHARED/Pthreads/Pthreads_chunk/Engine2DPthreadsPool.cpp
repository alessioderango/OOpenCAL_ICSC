#include "Engine2DPthreadsPool.h"

typedef void * (*THREADFUNCPTR)(void *);

template <class T, class S, class M>
Engine2DPthreadsPool<T,S,M>::Engine2DPthreadsPool(Config * config, char* executionContext)
{
    this->executionContext = executionContext;
    ConfigCategory* generalContext = config->getConfigCategory("GENERAL");
    ConfigCategory* shared = config->getConfigCategory("SHARED");
    this->nsteps = (intptr_t)generalContext->getConfigParameter("number_steps")->getValue();
    this->chunkSize=(intptr_t)shared->getConfigParameter("chunk_size")->getValue();
    pthread_mutex_init(&mutex,NULL);
    percPrec = 0;
    nChunk=0;
}

template <typename T, typename S, typename M>
Engine2DPthreadsPool<T, S, M>::Engine2DPthreadsPool()
{
    percPrec = 0;

}

template <typename T, typename S, typename M>
Engine2DPthreadsPool<T, S, M>::~Engine2DPthreadsPool()
{
    pthread_mutex_destroy(&mutex);
    pthread_barrier_destroy(&barrier);
}

template <typename T, typename S, typename M>
void *Engine2DPthreadsPool<T, S, M>::work(void *arg)
{
    data *myData = ((data*) (arg));
    unsigned myId = myData->id;
    Engine2DPthreadsPool *engine = myData->engine;

    
    struct timeval t0, t1, dt;

    auto start = std::chrono::steady_clock::now();

    int size = ((S*)engine->space)->getDimension().maxX*((S*)engine->space)->getDimension().maxY;
    int rowDim=((S*)engine->space)->getDimension().maxX;
    int dimX=((S*)engine->space)->getDimension().maxX;
    int dimY=((S*)engine->space)->getDimension().maxY;
    for(unsigned step = 0; step < engine->nsteps; ++step){
        if(myId == 0){
            ((S*)engine->space)->setActualStep(step);
            ((S*)engine->space)->startStep(step);;
            engine->updatePerc(step);
            
        }
        
        int endIndex=0;
        
        while (endIndex<size) {
            pthread_mutex_lock(&(engine->mutex));
            int startIndex=engine->nChunk*engine->chunkSize;
            engine->nChunk++;
            pthread_mutex_unlock(&(engine->mutex));
            if (startIndex>=size)
                endIndex=startIndex;
            else{
                endIndex = startIndex+engine->chunkSize;
                if (endIndex>size)
                    endIndex=size;
                for (int i = startIndex; i < endIndex; i++){
                engine->model->transitionFunction(i%rowDim,i/rowDim);
                }
            }
        }
        
        
        engine->waitAtBarrier();
        
        if(myId == 0){
            engine->nChunk=0;
            ((S*)engine->space)->swap();
        }

        engine->waitAtBarrier();
    }

    auto end = chrono::steady_clock::now();
    auto elapsed = chrono::duration_cast<chrono::milliseconds>(end - start).count();
    printf("thread [%d] execution time --> %.3f seconds.\n", myId, (elapsed/(float)1000));

    delete myData;
    return nullptr;
}

template <typename T, typename S, typename M>
void Engine2DPthreadsPool<T, S, M>::updatePerc(unsigned step)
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
void Engine2DPthreadsPool<T, S, M>::waitAtBarrier()
{
    pthread_barrier_wait(&barrier);
}

template <typename T, typename S, typename M>
inline void Engine2DPthreadsPool<T, S, M>::start()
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
