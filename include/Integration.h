#pragma once

#include <cstddef>
#include <functional>

using Function = std::function<double(double)>;
void validateInterval(double a, double b);

double integrateRectangle(const Function& f, double a, double b, std::size_t n);

double integrateTrapezoid(const Function& f, double a, double b, std::size_t n);

double integrateSimpson(const Function& f, double a, double b, std::size_t n);