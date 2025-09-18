#ifndef BallCell_H
#define BallCell_H


#include "../../base/Element.h"


class BallCell : public Element
{
private:
    int state;
    rgb outputColor{0, 0, 0};
public:
    OPENCALF BallCell()
    {
    }

    OPENCALF BallCell(int state)
    {
        this->state = state;
    }

    OPENCALF void setState(int s)
    {
        state = s;
    }

    OPENCALF int getState()
    {
        return state;
    }

    void composeElement(char *str)
    {
        this->state = atoi(str);
    }

    char *stringEncoding()
    {
        char *zstr = new char[4];
        // printf("aaaaaaaaaaaaaaaaaaaaaa %d \n", state);
        sprintf(zstr, "%d", state);
        return zstr;
    }

    rgb *outputValue()
    {
        if (state == 0)
            outputColor = rgb(255, 0, 0);
        else
            outputColor = rgb(0, 0, 0);

        return &outputColor;
    }

    void startStep(int step){
    }
    
};
#endif
