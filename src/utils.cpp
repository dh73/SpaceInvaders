#include "utils.h"

MLP::MLP() {
    std::default_random_engine gen(std::time(nullptr));
    std::uniform_real_distribution<double> dist(-1.0, 1.0);
    for (int i = 0; i < 2; ++i) 
        for (int j = 0; j < 3; ++j) 
            w1[i][j] = dist(gen);
    for (int j = 0; j < 3; ++j) {
        w2[j] = dist(gen);
        bias1[j] = dist(gen);
    }
    bias2 = dist(gen);
}

double MLP::sigmoid(double x) {
    return 1.0 / (1.0 + std::exp(-x));
}

double MLP::predict(double in1, double in2) {
    double h[3];
    for (int j = 0; j < 3; ++j) {
        h[j] = sigmoid(w1[0][j] * in1 + w1[1][j] * in2 + bias1[j]);
    }
    return sigmoid(h[0] * w2[0] + h[1] * w2[1] + h[2] * w2[2] + bias2);
}

void MLP::train(double in1, double in2, double target, double lr) {
    double h[3], pred = predict(in1, in2);
    double err = target - pred;
    double d_out = err * pred * (1 - pred);
    double d_h[3];
    for (int j = 0; j < 3; ++j) {
        h[j] = sigmoid(w1[0][j] * in1 + w1[1][j] * in2 + bias1[j]);
        d_h[j] = d_out * w2[j] * h[j] * (1 - h[j]);
        w1[0][j] += lr * d_h[j] * in1;
        w1[1][j] += lr * d_h[j] * in2;
        bias1[j] += lr * d_h[j];
        w2[j] += lr * d_out * h[j];
    }
    bias2 += lr * d_out;
}

QRNG::QRNG() : theta(0.0) {
    gen.seed(std::time(nullptr));
}

bool QRNG::measure() {
    theta += dist(gen) * M_PI;
    double prob = (1.0 + std::cos(theta)) / 2.0;
    return dist(gen) < prob;
}