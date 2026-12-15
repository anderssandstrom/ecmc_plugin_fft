#include <cmath>
#include <complex>
#include <cstdlib>
#include <iostream>
#include <vector>
#include "kissfft/kissfft.hh"

using Complex = std::complex<double>;
constexpr double tolerance = 1e-10;
const double pi = std::acos(-1.0);

void near(double actual, double expected, const char* label) {
  if (!std::isfinite(actual) || std::abs(actual - expected) > tolerance) {
    std::cerr << label << ": expected " << expected << ", got " << actual << '\n';
    std::exit(1);
  }
}

void testSpectrum(std::size_t n) {
  std::vector<Complex> input(n), output(n);
  kissfft<double> fft(n, false);
  // Same 1/N normalization as the plugin (not doubled one-sided amplitude).
  for (std::size_t i = 0; i < n; ++i) {
    const double t = 2 * pi * i / n;
    input[i] = 2.0 + 3.0 * std::sin(5 * t) + 0.8 * std::cos(13 * t);
  }
  fft.transform(input.data(), output.data());
  for (std::size_t k = 0; k <= n / 2; ++k) {
    const double expected = k == 0 ? 2.0 : k == 5 ? 1.5 : k == 13 ? 0.4 : 0.0;
    near(std::abs(output[k]) / n, expected, "two-tone spectrum");
  }
  // Reuse plan and buffers for successive measurements.
  for (auto& value : input) value = 0.0;
  fft.transform(input.data(), output.data());
  for (const auto& value : output) near(std::abs(value), 0, "zero input");
  for (std::size_t i = 0; i < n; ++i) input[i] = (i % 2 ? -1.0 : 1.0);
  if (n % 2 == 0) {
    fft.transform(input.data(), output.data());
    for (std::size_t k = 0; k <= n / 2; ++k)
      near(std::abs(output[k]) / n, k == n / 2 ? 1.0 : 0.0, "Nyquist");
  }
}

int main() {
  for (auto n : {64u, 120u, 127u, 4096u}) testSpectrum(n);
  std::cout << "FFT numerical regression tests passed\n";
}
