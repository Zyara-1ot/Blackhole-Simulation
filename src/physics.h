#pragma once
#include<vector>
struct Vec2{
    double x;
    double y;
};
struct Body{
    Vec2 pos;
    Vec2 vel;
};

void step(Body& b, Vec2 a, double dt);
Vec2 grGravity(Body b);
int simulateBH(Body& b, double dt, int maxSteps);
std::vector<Vec2> tracePath(Body& b, double dt, int maxSteps, int every);