#ifndef UTIL_H
#define UTIL_H

#include <vector>
#include <cmath>
#include <iostream>

using namespace std;

class util {

public:
    static double get_2D_distance(double, double, double, double);

    static double get_3D_distance(double, double, double, double, double, double);

    template<typename T>
    static pair<double, double> calculate_avg_std(const vector<T> &values) {
        if (values.empty()) {
            return {0.0, 0.0};
        }

        double sum = 0;
        for (const T &value: values) {
            sum += static_cast<double>(value);
        }

        double average = sum / values.size();

        if (values.size() == 1) {
            return {average, 0.0}; // Standard deviation is 0 for a single value
        }

        // Computed in double: for integer values, subtracting a truncated average
        // would give a wrong standard deviation.
        double sum_squared_diff = 0;
        for (const T &value: values) {
            double diff = static_cast<double>(value) - average;
            sum_squared_diff += diff * diff;
        }

        double std_dev = sqrt(sum_squared_diff / (values.size() - 1.0));

        return {average, std_dev};
    }
};

#endif //UTIL_H
