#include "curve.hpp"
#include <algorithm>

namespace dronity {

void Curve::setKeys(const std::vector<double>& times, const std::vector<double>& values) {
    m_times = times;
    m_values = values;
}

double Curve::evaluate(double t) const {
    if (m_times.empty()) return 0.0;
    if (t <= m_times.front()) return m_values.front();
    if (t >= m_times.back()) return m_values.back();

    auto it = std::upper_bound(m_times.begin(), m_times.end(), t);
    size_t idx = static_cast<size_t>(std::distance(m_times.begin(), it));
    size_t i0 = idx - 1;
    size_t i1 = idx;
    double t0 = m_times[i0];
    double t1 = m_times[i1];
    double v0 = m_values[i0];
    double v1 = m_values[i1];
    double alpha = (t - t0) / (t1 - t0);
    return v0 + (v1 - v0) * alpha;
}

} // namespace dronity
