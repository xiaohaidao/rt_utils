
#include <stdio.h>

#include <algorithm>
#include <array>
#include <complex>
#include <numeric>
#include <vector>

// reference: https://zjuturtle.com/2017/12/26/fft/
// reference: https://en.wikipedia.org/wiki/Cooley%E2%80%93Tukey_FFT_algorithm

namespace detail {

constexpr double PI = M_PI;
// const double PI = acos(-1);
constexpr inline bool is_power2(size_t n) { return (n & (n - 1)) == 0; }

template <typename T> struct get_complex { using type = T; };
template <typename T> struct get_complex<std::complex<T>> : get_complex<T> {};
template <typename T> using get_complex_t = typename get_complex<T>::type;

template <bool inverse> struct fft_impl;

struct fft_radix {
  template <bool inverse = false, typename T = std::complex<double>, size_t N>
  constexpr void radix2fft(std::array<T, N> &a) {

    constexpr int n = N;
    if constexpr (n == 1) {
      return;
    } else {
      static_assert((n & (n - 1)) == 0, "size is not power of 2");

      std::array<T, n / 2> a0, a1;
      for (int i = 0; 2 * i < n; i++) {
        a0[i] = a[2 * i];
        a1[i] = a[2 * i + 1];
      }
      radix2fft<inverse>(a0);
      radix2fft<inverse>(a1);

      constexpr double ang = 2 * PI / n * (inverse ? -1 : 1);
      T w(1), wn(cos(ang), sin(ang));
      for (int i = 0; 2 * i < n; i++) {
        a[i] = a0[i] + w * a1[i];
        a[i + n / 2] = a0[i] - w * a1[i];
        if constexpr (inverse) {
          a[i] /= 2;
          a[i + n / 2] /= 2;
        }
        w *= wn;
      }
    }
  }
  template <bool inverse = false, typename container_complex_t>
  constexpr void radix2fft(container_complex_t &a) {
    int n = a.size();
    if (n == 1) {
      return;
    }

    container_complex_t a0(n / 2), a1(n / 2);
    for (int i = 0; 2 * i < n; i++) {
      a0[i] = a[2 * i];
      a1[i] = a[2 * i + 1];
    }
    radix2fft<inverse>(a0);
    radix2fft<inverse>(a1);

    using T = typename container_complex_t::value_type;
    const double ang = 2 * PI / n * (inverse ? -1 : 1);
    T w(1), wn(cos(ang), sin(ang));
    for (int i = 0; 2 * i < n; i++) {
      a[i] = a0[i] + w * a1[i];
      a[i + n / 2] = a0[i] - w * a1[i];
      if constexpr (inverse) {
        a[i] /= 2;
        a[i + n / 2] /= 2;
      }
      w *= wn;
    }
  }
};

struct fft_rader {
  bool isprime(size_t n) {
    if (n <= 1)
      throw std::invalid_argument("Prime/Composite test should bigger than 1");
    if (n == 2)
      return true;
    if (n % 2 == 0)
      return false;
    size_t end = static_cast<size_t>(sqrt(n));
    for (size_t start = 3; start <= end; start += 2) {
      if (n % start == 0)
        return false;
    }
    return true;
  }

  bool isPrimitiveRoot(size_t p, size_t m) {

    size_t tot = m - 1;
    auto factors = factor(tot);

    // TODO faster possible
    if (expModuloN(p, tot / factors.first, m) == 1)
      return false;
    if (expModuloN(p, tot / factors.second, m) == 1)
      return false;
    return true;
  }

  std::pair<size_t, size_t> factor(size_t n) {
    if (1 == n) {
      return std::make_pair(1, n);
    }
    size_t factor1;
    for (size_t i = 2; i <= n; i++) {
      while (n != i) {
        if (n % i == 0) {
          factor1 = i;
        } else {
          break;
        }
      }
    }
    return std::make_pair(factor1, n);
  }

  size_t expModuloN(size_t a, size_t k, size_t n) {
    if (k == 0)
      return 1;
    if (k == 1)
      return a % n;
    if (k == 2)
      return (a * a) % n;
    size_t k1 = k / 2;
    size_t k2 = k - k1;
    if (k1 < k2) {
      size_t tmp1 = expModuloN(a, k1, n);
      size_t tmp2 = (tmp1 * a) % n;
      return (tmp1 * tmp2) % n;
    } else {
      size_t tmp = expModuloN(a, k1, n);
      return (tmp * tmp) % n;
    }
  }

  size_t expModuloNInverse(size_t a, size_t k, size_t n) {
    if (k == 0)
      return 1;
    if (k == 1) {
      for (size_t inverse = 0; inverse <= n - 1; inverse++) {
        if ((a * inverse) % n == 1)
          return inverse;
      }
      throw std::runtime_error("modular inverse not found!");
    }
    size_t modInverse = expModuloNInverse(a, 1, n);
    return expModuloN(modInverse, k, n);
  }

  size_t nextPowerOf2(size_t n) {
    if (n < 0)
      return n;
    unsigned int p = 1;
    if (n && !(n & (n - 1)))
      return n;

    while (p < n) {
      p <<= 1;
    }
    return p;
  }

  size_t findPrimitiveRoot(size_t n) {
    if (!isprime(n))
      throw std::invalid_argument("n should be prime!");
    for (size_t primeRootCandidate = 2; primeRootCandidate <= n - 1;
         primeRootCandidate++) {
      if (isPrimitiveRoot(primeRootCandidate, n))
        return primeRootCandidate;
    }
    printf("n %zu\n", n);
    throw std::runtime_error("Prime root not found");
  }

  template <bool inverse = false, typename container_complex_t,
            typename container_t>
  container_complex_t raderfft(const container_t &data) {
    using complex_t = typename container_complex_t::value_type;
    constexpr double DOUBLE_PI = PI * 2;
    auto N = data.size();
    auto X0 = std::accumulate(data.cbegin(), data.cend(), complex_t(0.0, 0.0));
    auto g = findPrimitiveRoot(data.size());
    container_complex_t aq, bq, product;
    std::vector<size_t> aqIndex, bqIndex;

    aqIndex.emplace_back(1);
    bqIndex.emplace_back(1);
    aq.emplace_back(data[1]);
    bq.emplace_back(complex_t(cos(DOUBLE_PI / N), -sin(DOUBLE_PI / N)));
    auto exp = expModuloN(g, static_cast<size_t>(1), N);
    auto expInverse = expModuloNInverse(g, static_cast<size_t>(1), N);
    auto expInverseBase = expInverse;

    for (size_t index = 1; index <= N - 2; index++) {
      aqIndex.emplace_back(exp);
      bqIndex.emplace_back(expInverse);

      aq.emplace_back(data[exp]);
      auto tmp = expInverse * DOUBLE_PI / N;
      bq.emplace_back(complex_t(cos(tmp), -sin(tmp)));

      exp = (exp * g) % N;
      expInverse = (expInverse * expInverseBase) % N;
    }

    // 补零
    auto M = nextPowerOf2(2 * N - 3);
    if (M != N - 1) {
      aq.insert(aq.begin() + 1, M - N + 1, complex_t(0.0, 0.0));
      for (size_t index = 0; index < M - N + 1; index++)
        bq.emplace_back(bq[index]);
    }

    fft_radix{}.radix2fft(aq);
    fft_radix{}.radix2fft(bq);
    for (size_t index = 0; index <= M - 1; index++) {
      product.emplace_back(aq[index] * bq[index]);
    }
    fft_radix{}.radix2fft<true>(product);
    container_complex_t result(N);
    result[0] = X0;

    for (size_t index = 0; index < N - 1; index++)
      result[bqIndex[index]] =
          product[index] / static_cast<double>(M) + data[0];

    return result;
  }
};

struct fft_mixed {
  constexpr std::pair<size_t, size_t> find_factor(size_t v) {
    size_t sqrtN = static_cast<size_t>(std::sqrt(v));

    for (size_t i = sqrtN; i >= 1; --i) {
      if (v % i == 0) {
        size_t factor1 = i;
        size_t factor2 = v / i;
        return std::make_pair(factor1, factor2);
      }
    }
    return std::make_pair(1, v);
  }

  template <bool inverse, class complex_t, class container_t>
  constexpr complex_t mixfft1_too_slow(container_t &&x, size_t N1, size_t N2,
                                       size_t k1, size_t k2) {
    complex_t f = 0;
    for (size_t n1 = 0; n1 < N1; ++n1) {
      complex_t v = 0;
      for (size_t n2 = 0; n2 < N2; ++n2) {
        double p = -2 * PI * n2 * k2 / N2 * (inverse ? -1 : 1);
        v += x[N1 * n2 + n1] * complex_t(cos(p), sin(p));
      }
      double p = -2 * PI * n1 * (N2 * k1 + k2) / (N1 * N2) * (inverse ? -1 : 1);
      f += v * complex_t(cos(p), sin(p));
    }
    if constexpr (inverse) {
      return f / complex_t(N1 * N2);
    } else {
      return f;
    }
  }
  // template <bool inverse, class complex_t, class container_t>
  // constexpr complex_t mixfft1(container_t &&x, size_t N1, size_t N2, size_t
  // k1,
  //                             size_t k2) {
  //   double p = -2 * PI * k2 / N2 * (inverse ? -1 : 1);
  //   complex_t n2arr[N2];
  //   for (size_t n2 = 0; n2 < N2; ++n2) {
  //     double p1 = p * n2;
  //     n2arr[n2] = complex_t(cos(p1), sin(p1));
  //   }

  //   p = -2 * PI * (N2 * k1 + k2) / (N1 * N2) * (inverse ? -1 : 1);
  //   complex_t n1arr[N1];
  //   for (size_t n1 = 0; n1 < N1; ++n1) {
  //     double p1 = p * n1;
  //     n1arr[n1] = complex_t(cos(p1), sin(p1));
  //   }

  //   complex_t f = 0;
  //   for (size_t n1 = 0; n1 < N1; ++n1) {
  //     complex_t v;
  //     for (size_t n2 = 0; n2 < N2; ++n2) {
  //       v += (x[N1 * n2 + n1] * n2arr[n2]);
  //     }
  //     double p1 = p * n1;
  //     f += (v * n1arr[n1]);
  //   }
  //   if constexpr (inverse) {
  //     return f / complex_t(N1 * N2);
  //   } else {
  //     return f;
  //   }
  // }

  template <bool inverse = false, class container_complex_t, class container_t>
  constexpr void mixfft(container_t &&x, container_complex_t &X) {
    using value_t =
        typename container_complex_t::value_type; // std::complex<value_t>

    fft_impl<inverse> fft_impl{};
    if (is_power2(x.size())) {
      X = fft_impl(x);
      return;
    }

    auto N = x.size();
    auto N1N2 = fft_rader{}.factor(x.size());
    size_t N1 = N1N2.first;
    // size_t N2 = N1N2.second;
    size_t N2 = N / N1;
    if (N1 == 1) {
      X = fft_rader{}.raderfft<inverse, container_complex_t>(x);
      return;
    }

    // for (size_t k1 = 0; k1 < N1; ++k1) {
    //   for (size_t k2 = 0; k2 < N2; ++k2) {
    //     X[k1 * N2 + k2] = mixfft1<inverse, value_t>(
    //         std::forward<container_t>(x), N1, N2, k1, k2);
    //   }
    // }
    constexpr double DOUBLE_PI = PI * 2;
    for (size_t n1 = 0; n1 < N1; n1++)
      for (size_t n2 = 0; n2 < N2; n2++)
        X[n1 * N1 + n2] = x[N1 * n2 + n1];
    for (size_t n1 = 0; n1 < N1; n1++) {
      std::vector<value_t> row(N2);
      for (size_t i = 0; i < N2; i++)
        row[i] = X[n1 * N1 + i];
      auto tmp = fft_impl(row);
      for (size_t n2 = 0; n2 < N2; n2++)
        X[n1 * N1 + n2] = tmp[n2] * value_t(cos(DOUBLE_PI * n1 * n2 / N),
                                            -sin(DOUBLE_PI * n1 * n2 / N));
    }
    for (size_t n2 = 0; n2 < N2; n2++) {
      std::vector<value_t> col(N1);
      for (size_t n1 = 0; n1 < N1; n1++)
        col[n1] = X[n1 * N1 + n2];
      auto tmp = fft_impl(col);
      for (size_t n1 = 0; n1 < N1; n1++)
        X[n1 * N1 + n2] = tmp[n1];
    }
    auto result = X;
    for (size_t n1 = 0; n1 < N1; n1++)
      for (size_t n2 = 0; n2 < N2; n2++)
        result[N2 * n1 + n2] = X[n1 * N1 + n2];
    X = result;
  }
};

template <bool inverse> struct fft_impl {
  template <class T> using get_complex_t = get_complex_t<T>;

  template <class V, size_t N>
  std::array<std::complex<get_complex_t<V>>, N>
  operator()(const std::array<V, N> &x) {
    using value_t = get_complex_t<V>;

    if constexpr (is_power2(N)) {
      std::array<std::complex<value_t>, N> X;
      std::transform(x.cbegin(), x.cend(), X.begin(),
                     [](V const &v) { return v; });
      fft_radix{}.radix2fft<inverse>(X);
      return X;
    } else {
      std::array<std::complex<value_t>, N> X;
      fft_mixed{}.mixfft<inverse>(x, X);
      return X;
    }
  }
  template <template <class...> class T, class V, class... Args>
  T<std::complex<get_complex_t<V>>, Args...>
  operator()(const T<V, Args...> &x) {
    using value_t = get_complex_t<V>;

    if (is_power2(x.size())) {
      T<std::complex<value_t>, Args...> X(x);
      fft_radix{}.radix2fft<inverse>(X);
      return X;
    } else {
      T<std::complex<value_t>, Args...> X(x.size());
      fft_mixed{}.mixfft<inverse>(x, X);
      return X;
    }
  }
};

template <bool inverse = false> struct Normalization {
  template <class T> void operator()(T &v) {
    size_t size = v.size();
    using value_t = typename T::value_type;
    if constexpr (inverse) {
      v[0] *= size;
      for (size_t i = 1; i < size; ++i) {
        v[i] = v[i] * value_t(size / 2.);
      }
    } else {
      v[0] /= size;
      for (size_t i = 1; i < size; ++i) {
        v[i] = v[i] * value_t(2. / size);
      }
    }
  }
};

} // namespace detail

// inline detail::fft_impl<false, true> mixed_fft{};
// inline detail::fft_impl<true, true> mixed_ifft{};
inline detail::fft_impl<false> calc_fft{};
inline detail::fft_impl<true> calc_ifft{};
inline detail::Normalization<false> calc_normal{};
inline detail::Normalization<true> calc_inormal{};

int fft2() {
  // std::vector<std::complex<double>> v(128);
  // std::array<std::complex<double>, 128> v;
  // std::vector<std::complex<double>> v(120);
  // std::array<std::complex<double>, 120> v;
  // std::vector<double> v(120);
  // std::vector<double> v(61440);
  std::vector<std::complex<double>> v(61440);
  // std::array<double, 65536> v;
  // std::array<std::complex<double>, 65536> v;
  // std::array<double, 61440> v;
  printf("value: ");
  int c = 0;
  for (auto &i : v) {
    // if (c < 100)
    i = sin(c * M_PI / 180.);
    printf("%f ", std::abs(i));
    ++c;
  }
  printf("\n");

  auto f = calc_fft(v);
  // auto f = mixed_fft(v);
  // std::vector<double> ff;
  // std::transform(f.cbegin(), f.cend(), std::back_inserter(ff),
  //                [](const std::complex<double> &x) { return std::abs(x); });
  // detail::Normalization<false>{}(ff);
  printf("fft  : ");
  for (auto const &i : f) {
    printf("%f ", std::abs(i));
  }
  printf("\n");
  // auto iff = ttt::FFT::ifft(f);
  auto iff = calc_ifft(f);
  printf("ifft  : ");
  for (auto const &i : iff) {
    printf("%f ", abs(i));
  }
  printf("\n");
  return 0;
}

// int fft3() {
//   std::array<std::complex<double>, 128> v = {};
//   // std::array<std::complex<double>, 8> v = {1,1,1,1,1,1,1,1};
//   printf("value: ");
//   int c = 0;
//   for (auto &i : v) {
//     if (c < 100)
//       i = sin(c * M_PI / 180.);
//     printf("%f ", abs(i));
//     ++c;
//   }
//   printf("\n");
//   auto ff = fft_tr(v);
//   printf("fft  : ");
//   for (auto const &i : ff) {
//     printf("%f ", abs(i));
//   }
//   printf("\n");
//   return 0;
// }
// int fft1() {
//   std::array<std::complex<double>, 128> v = {};
//   // std::array<std::complex<double>, 8> v = {1,1,1,1,1,1,1,1};
//   printf("value: ");
//   int c = 0;
//   for (auto &i : v) {
//     if (c < 100)
//       i = sin(c * M_PI / 180.);
//     printf("%f ", abs(i));
//     ++c;
//   }
//   printf("\n");
//   auto ff = radix2fft(v);
//   printf("fft  : ");
//   for (auto const &i : ff) {
//     printf("%f ", abs(i));
//   }
//   printf("\n");
//   // radix2ifft(v);
//   // printf("ifft  : ");
//   // for (auto const& i : v) {
//   //     printf("%f ", abs(i));
//   // }
//   // printf("\n");
//   return 0;
// }
// int fft11() {
//   std::vector<std::complex<double>> v(128);
//   // std::array<std::complex<double>, 8> v = {1,1,1,1,1,1,1,1};
//   printf("value: ");
//   int c = 0;
//   for (auto &i : v) {
//     if (c < 100)
//       i = sin(c * M_PI / 180.);
//     printf("%f ", abs(i));
//     ++c;
//   }
//   printf("\n");
//   auto ff = radix2fft(v);
//   printf("fft  : ");
//   for (auto const &i : ff) {
//     printf("%f ", abs(i));
//   }
//   printf("\n");
//   // radix2ifft(v);
//   // printf("ifft  : ");
//   // for (auto const& i : v) {
//   //     printf("%f ", abs(i));
//   // }
//   // printf("\n");
//   return 0;
// }

int main(int args, char **argv) {
  // fft1();
  fft2();
  // fft3();
}
