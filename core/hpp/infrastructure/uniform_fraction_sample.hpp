#ifndef UNIFORM_FRACTION_SAMPLE_HPP
#define UNIFORM_FRACTION_SAMPLE_HPP

#include <random>

// Samples a number from zero up to, but not including, one, every such number being equally likely.
template<typename IEngine>
struct uniform_fraction_sample {
    uniform_fraction_sample(IEngine& engine);
    double sample_fraction();

private:
    IEngine& engine_;
};

template<typename IEngine>
uniform_fraction_sample<IEngine>::uniform_fraction_sample(IEngine& engine)
    : engine_(engine) {}

template<typename IEngine>
double uniform_fraction_sample<IEngine>::sample_fraction() {
    std::uniform_real_distribution<double> fractions(0.0, 1.0);
    return fractions(engine_);
}

#endif
