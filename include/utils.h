#ifndef UTILS_H
#define UTILS_H

#include <random>
#include <ctime>
#include <cmath>

struct MLP {
    double w1[2][3], w2[3], bias1[3], bias2;
    
    MLP();
    double sigmoid(double x);
    double predict(double in1, double in2);
    void train(double in1, double in2, double target, double lr = 0.01);
};

struct QRNG {
    double theta;
    std::default_random_engine gen;
    std::uniform_real_distribution<double> dist{0.0, 1.0};
    
    QRNG();
    bool measure();
};

#endif