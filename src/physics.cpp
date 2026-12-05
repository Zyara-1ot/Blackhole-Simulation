#include<cmath>
#include "physics.h"

Vec2 grGravity(Body b) {
    double r = std::sqrt(b.pos.x * b.pos.x + b.pos.y * b.pos.y);
    double L = b.pos.x * b.vel.y - b.pos.y * b.vel.x;
    double k = 1.0 / (r * r * r) * (1.0 + 3.0 * L * L / (r * r));
    return Vec2{ -k * b.pos.x, -k * b.pos.y };
}

void step(Body& b, Vec2 a, double dt) {
    b.vel.x = b.vel.x + a.x * dt;
    b.vel.y = b.vel.y + a.y * dt;
    b.pos.x = b.pos.x + b.vel.x * dt;
    b.pos.y = b.pos.y + b.vel.y * dt;
}

int simulateBH(Body& b, double dt, int maxSteps) {
    for (int i = 0; i < maxSteps; i++) {
        Vec2 a = grGravity(b);
        step(b,a,dt);
        double R = std::sqrt(b.pos.x * b.pos.x + b.pos.y * b.pos.y);
        if(R<2){
            return i;}
    }
    return -1;
}

std::vector<Vec2> tracePath(Body& b, double dt, int maxSteps, int every) {
    std::vector<Vec2> path;
    for (int i = 0; i < maxSteps; i++) {
        Vec2 a = grGravity(b);
        step(b, a, dt);
        double R = std::sqrt(b.pos.x * b.pos.x + b.pos.y * b.pos.y);
        if (i % every == 0) path.push_back(b.pos);
        if (R < 2.0) { path.push_back(b.pos); return path; }
    }
    return path;
}
