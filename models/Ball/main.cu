#include "Ball.h" 
#include "../../base/main.cpp" 
int main(int argc, char* argv[]) {
	CUDA2D(Ball,BallCell, argv[1]);
}