#include "BallCell.h"
#include "../../base/Model2D.h"
#include "dummy.h"
#include "unistd.h"


void remove_spaces(char* s) {
    char* d = s;
    do {
        while (*d == ' ' || *d == '\t' || *d == '\n') {
            ++d;
        }
    } while (*s++ = *d++);
}

class redMax:public redFuncType<int>{
OPENCALF void update(int& reduced,int value){
        //printf("redCriteria(%d,%d)\n",reduced,value);
        //usleep(100000);
        //reduced+=value;
        if (value>reduced)
            reduced=value;
    }
};

class redMin:public redFuncType<int>{
OPENCALF void update(int& reduced,int value){
        //printf("redCriteria(%d,%d)\n",reduced,value);
        //usleep(100000);
        //reduced+=value;
        if (value>0 && value<reduced)
            reduced=value;
    }
};

class redSum:public redFuncType<int>{
    OPENCALF void update(int& reduced,int value){
            reduced+=value;
    }
};

template <class S>
class Ball : public Model2D<BallCell, S, Ball<S>>
{
    
public:
    int dirX=1;
    int dirY=1;
    int centerX;
    int centerY;
    int radious;

    int dummyIteration = 0; 
    int dummyIterationUnbalanced = 0; 


    
    Ball()
    {
        FILE *fptr;
        fptr = fopen("Ball.txt", "r");
        if (fptr == NULL)
        {
            printf("Ball.txt does not exist");
            exit(EXIT_FAILURE);
        }
        char * line = NULL;
        int read;
        size_t len=0;
        while ((read = getline(&line, &len, fptr)) != -1) {
            char* parName  = strtok (line,"=");
            char* valueStr = strtok (NULL,"=");
            remove_spaces(parName);
            remove_spaces(valueStr);
            char* vStr = new char[strlen(valueStr)];
            strcpy(vStr, valueStr);
            // printf("parName |%s| \n", parName);
            // printf("valueStr |%s| \n", vStr);
            if (!strcmp(parName,"dummy_iteration"))
                dummyIteration=atoi(vStr);
            if (!strcmp(parName,"dummy_iteration_unbalanced"))
                dummyIterationUnbalanced=atoi(vStr);
        }
        fclose(fptr);
        printf("dummy_iteration=%d\ndummy_iteration_unbalanced=%d\n",dummyIteration,dummyIterationUnbalanced);
    }

   
    
    void init()
    {
        //this->space->template createReducer<int>(redCriteria, "max", 0);
        REDUCER_CREATE(redMax,"max",0,int,true);
        REDUCER_CREATE(redMin,"min",10000,int,true);
        REDUCER_CREATE(redSum,"sum",0,int,true);
        RangeCoord d = this->space->getDimension();
        cout << "d.maxX " << d.maxX << endl;
        cout << "d.maxY  " << d.maxY  << endl;
        centerX = d.maxX / 2;
        centerY = d.maxY / 2 + 20;
        radious = d.maxX / 8;
        cout << "centerX " << centerX << endl;
        cout << "centerY " << centerY << endl;
        cout << "radious " << radious << endl;
        
        for (int y = d.minY; y < d.maxY; y++)
        {
            for (int x = d.minX; x < d.maxX; x++)
            {
                int state = 0;
                if (sqrt(pow(x - centerX, 2) + pow(y - centerY, 2)) < radious){
                    
                    state = x;
                    //printf("primo >0 -->x=%d y=%d\n",x,y);
                    // exit(0);
                    //this->space->reducer->template update<int>(x,y, state);
                    REDUCER_UPDATE_INIT("max",x,y,state,int);
                    REDUCER_UPDATE_INIT("min",x,y,state,int);
                    REDUCER_UPDATE_INIT("sum",x,y,state,int);
                }
                BallCell c(state);
                
                this->space->initCell(x, y, c);
                
            }
            //  printf("fine riga %d init model\n",y);
        }
        printf("fine init model\n");
    }

    OPENCALF void transitionFunction(int x, int y)
    {
        //printf("transition function\n");
	    BallCell cNeigh = this->space->getCell(x - dirX, y - dirY);
	    BallCell c = this->space->getCell(x, y);
        int tmp = c.getState();
        dummycomputation(dummyIteration);
        
        if(c.getState() > 0)
        {       
            dummycomputation(dummyIterationUnbalanced);
            
        }
        if (x==0 && y==0){
            int max = REDUCER_GET_VALUE("max",int);
            int min = REDUCER_GET_VALUE("min",int);
            int sum = REDUCER_GET_VALUE("sum",int);
            int step=this->space->getStepCorrente();
            if (step%100==0){
                printf("trans step %d MAX: AFTER number of 1s=%d\n",step,max);
                printf("trans step %d MIN: AFTER number of 1s=%d\n",step,min);
                printf("trans step %d SUM: AFTER number of 1s=%d\n",step,sum);
            }
            // exit(0);
        }
        c.setState(cNeigh.getState());
            this->space->setCell(x, y, c);

    }

    OPENCALF void reducerUpdate(int x, int y, BallCell c)
    {
        // if (x==250 && y== 250)
        //     printf("cellState=%d\n",c.getState());
        REDUCER_UPDATE("max",c.getState(),int,c.getState() > 0);
        REDUCER_UPDATE("min",c.getState(),int,c.getState() > 0);
        REDUCER_UPDATE("sum",c.getState(),int,c.getState() > 0);
    }


    OPENCALF void endStep(int step)
    {
        
        REDUCER_REDUCE("max",int);
        REDUCER_REDUCE("min",int);
        REDUCER_REDUCE("sum",int);
        // //printf("dopo endstep modello %d\n", step);
        int max = REDUCER_GET_VALUE("max",int);
        int min = REDUCER_GET_VALUE("min",int);
        int sum = REDUCER_GET_VALUE("sum",int);
        if (step%100==0 || step==-1){
            printf("step %d MAX: AFTER number of 1s=%d\n",step,max);
            printf("step %d MIN: AFTER number of 1s=%d\n",step,min);
            printf("step %d SUM: AFTER number of 1s=%d\n",step,sum);
        }
        // exit(0);

    }



    void finalize()
    {
        cout << "finish " << endl;
    }
};
