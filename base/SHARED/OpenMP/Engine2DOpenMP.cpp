#include "Engine2DOpenMP.h"
#include <stdint.h>

template <typename T, typename S, typename M>
void Engine2DOpenMP<T, S, M>::updatePerc(unsigned step)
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
Engine2DOpenMP<T, S, M>::Engine2DOpenMP(Config * config, char* executionContext)
{
    this->executionContext = executionContext;
    ConfigCategory* generalContext = config->getConfigCategory("GENERAL");
    this->nsteps = (intptr_t)generalContext->getConfigParameter("number_steps")->getValue();
    percPrec = 0;
}

template <typename T, typename S, typename M>
inline Engine2DOpenMP<T, S, M>::Engine2DOpenMP()
{
    percPrec = 0;
}

template <typename T, typename S, typename M>
void Engine2DOpenMP<T, S, M>::start()
{
    this->model->init();
    int numThread = ((S*)this->space)->getNThreads();

    RangeCoord myRange = ((S*)this->space)->getDimension();

    double start = omp_get_wtime();
    
    for(int step = 0; step < this->nsteps; ++step){
        ((S*)this->space)->setActualStep(step);
        ((S*)this->space)->startStep(step);
        updatePerc(step);

        
        #pragma omp parallel for num_threads(numThread)
        for (unsigned x = myRange.minX; x < myRange.maxX; x++)
        {
            for (unsigned y = myRange.minY; y < myRange.maxY; y++)
            {
                this->model->transitionFunction(x,y);
            }
        }

        ((S*)this->space)->swap();
    }

    double end = omp_get_wtime();
    double elapsed = end - start;
    printf("execution time --> %.3f seconds.\n", elapsed);
}
