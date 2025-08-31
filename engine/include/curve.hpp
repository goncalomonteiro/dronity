#pragma once
#include <vector>

namespace dronity {

// Simple linear curve evaluator placeholder
class Curve {
public:
    void setKeys(const std::vector<double>& times, const std::vector<double>& values);
    double evaluate(double t) const;

private:
    std::vector<double> m_times;
    std::vector<double> m_values;
};

} // namespace dronity
