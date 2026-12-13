#pragma once

#include <cmath>

namespace mtp
{
    // Biquad RBJ w podwójnej precyzji (stabilny także dla niskich częstotliwości przy 4x oversamplingu)
    struct Biquad
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
        double z1 = 0.0, z2 = 0.0;

        inline float process (float xf) noexcept
        {
            const double x = xf;
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return (float) y;
        }

        void reset() noexcept { z1 = z2 = 0.0; }
        void setIdentity()    { b0 = 1.0; b1 = b2 = a1 = a2 = 0.0; }

        static double clampF (double fs, double f) { return std::fmin (std::fmax (f, 5.0), fs * 0.45); }

        void setLowPass (double fs, double f, double q)
        {
            f = clampF (fs, f);
            const double w = 2.0 * 3.141592653589793 * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
            set ((1.0 - c) * 0.5, 1.0 - c, (1.0 - c) * 0.5, 1.0 + al, -2.0 * c, 1.0 - al);
        }

        void setHighPass (double fs, double f, double q)
        {
            f = clampF (fs, f);
            const double w = 2.0 * 3.141592653589793 * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
            set ((1.0 + c) * 0.5, -(1.0 + c), (1.0 + c) * 0.5, 1.0 + al, -2.0 * c, 1.0 - al);
        }

        void setPeak (double fs, double f, double q, double dB)
        {
            f = clampF (fs, f);
            const double A = std::pow (10.0, dB / 40.0);
            const double w = 2.0 * 3.141592653589793 * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
            set (1.0 + al * A, -2.0 * c, 1.0 - al * A, 1.0 + al / A, -2.0 * c, 1.0 - al / A);
        }

        void setLowShelf (double fs, double f, double q, double dB)
        {
            f = clampF (fs, f);
            const double A = std::pow (10.0, dB / 40.0);
            const double w = 2.0 * 3.141592653589793 * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
            const double sa = 2.0 * std::sqrt (A) * al;
            set (A * ((A + 1.0) - (A - 1.0) * c + sa),
                 2.0 * A * ((A - 1.0) - (A + 1.0) * c),
                 A * ((A + 1.0) - (A - 1.0) * c - sa),
                 (A + 1.0) + (A - 1.0) * c + sa,
                 -2.0 * ((A - 1.0) + (A + 1.0) * c),
                 (A + 1.0) + (A - 1.0) * c - sa);
        }

        void setHighShelf (double fs, double f, double q, double dB)
        {
            f = clampF (fs, f);
            const double A = std::pow (10.0, dB / 40.0);
            const double w = 2.0 * 3.141592653589793 * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
            const double sa = 2.0 * std::sqrt (A) * al;
            set (A * ((A + 1.0) + (A - 1.0) * c + sa),
                 -2.0 * A * ((A - 1.0) + (A + 1.0) * c),
                 A * ((A + 1.0) + (A - 1.0) * c - sa),
                 (A + 1.0) - (A - 1.0) * c + sa,
                 2.0 * ((A - 1.0) - (A + 1.0) * c),
                 (A + 1.0) - (A - 1.0) * c - sa);
        }

    private:
        void set (double nb0, double nb1, double nb2, double na0, double na1, double na2)
        {
            b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0;
        }
    };
}
