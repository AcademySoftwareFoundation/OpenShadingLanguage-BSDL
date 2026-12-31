// Copyright Contributors to the Open Shading Language project.
// SPDX-License-Identifier: BSD-3-Clause
// https://github.com/AcademySoftwareFoundation/OpenShadingLanguage

#pragma once

#include <array>
#include <tuple>

#include <BSDL/MTX/bsdf_chianghair_decl.h>

BSDL_ENTER_NAMESPACE

namespace mtx
{

template <typename BSDF_ROOT>
template <typename T>
BSDL_INLINE_METHOD ChiangHairLobe<BSDF_ROOT>::ChiangHairLobe(T*                lobe,
                                                             const Imath::V3f& tangent,
                                                             const Imath::V3f& wo,
                                                             float             roughness,
                                                             float             lambda_0,
                                                             bool              tr):
    Base(lobe, tangent, wo, roughness, lambda_0, tr)
{
}

template <typename BSDF_ROOT>
template <typename T>
BSDL_INLINE_METHOD ChiangHairLobe<BSDF_ROOT>::ChiangHairLobe(T*                 lobe,
                                                             const BsdfGlobals& globals,
                                                             const Data&        data):
    Base(lobe, data.T, globals.wo, 0.0f, globals.lambda_0, true),
    offset(CLAMP(data.cuticle_angle, 0.0f, 1.0f) - 0.5f)
{
    Base::sample_filter = globals.get_sample_filter(Base::frame.Z, false);

    const float input_ior = CLAMP(data.IOR, 1.001f, BIG);
    const float eta       = globals.relative_eta(input_ior);
    auto        vs        = variances(data, globals);
    v                     = vs.first;
    s                     = vs.second;
    Base::set_roughness(std::max({ v[0], v[1], v[2], v[3] }));

    // Compute hair coordinate system terms related to _wo_
    const float sinThetaO = CLAMP(globals.wo.dot(Base::frame.Z), -1.0f, 1.0f);
    const float cosThetaO = sqrtf(MAX(1 - SQR(sinThetaO), 0.0f));
    // Usually wo lies in the frame's XZ plane, so phiO is zero. When wo is
    // nearly parallel to the tangent, Frame uses an arbitrary fallback basis
    // and phiO can be non-zero; it must still be included in eval and sample.
    phiO = BSDLConfig::Fast::atan2f(globals.wo.dot(Base::frame.Y),
                                    globals.wo.dot(Base::frame.X));

    constexpr auto fast_exp  = BSDLConfig::Fast::expf;
    constexpr auto fast_asin = BSDLConfig::Fast::asinf;
    const float    h         = CLAMP(data.h, -1.0f, 1.0f);
    gammaO                   = fast_asin(h);

    // Compute $\cos \thetat$ for refracted ray
    float sinThetaT = sinThetaO / eta;
    float cosThetaT = sqrtf(MAX(1 - SQR(sinThetaT), 0.0f));

    // Compute $\gammat$ for refracted ray
    float etap      = sqrtf(MAX(SQR(eta) - SQR(sinThetaO), 0.0f)) / MAX(cosThetaO, 1e-6f);
    float sinGammaT = CLAMP(h / MAX(etap, 1e-6f), -1.0f, 1.0f);
    float cosGammaT = sqrtf(MAX(1 - SQR(sinGammaT), 0.0f));
    gammaT          = fast_asin(sinGammaT);

    // Compute the transmittance _T_ of a single path through the cylinder
    float l          = 2 * cosGammaT / MAX(cosThetaT, 1e-6f);
    Power absorption = globals.wave(data.absorption);
    Power tau([&](int i) { return fast_exp(-absorption[i] * l); }, globals.lambda_0);

    ap = Ap(cosThetaO, eta, h, tau, globals.lambda_0);
    ap[0] *= globals.wave(data.R_tint).clamped(0.0f, BIG);
    ap[1] *= globals.wave(data.TT_tint).clamped(0.0f, BIG);
    ap[2] *= globals.wave(data.TRT_tint).clamped(0.0f, BIG);
    ap[3] *= globals.wave(data.TRT_tint).clamped(0.0f, BIG);

    for (int i = 0; i <= P_MAX; ++i) {
        has_energy |= !ap[i].is_zero();
        cdf[i] = ap[i].max();
    }
    cdf.build();
}

template <typename BSDF_ROOT>
BSDL_INLINE_METHOD std::tuple<float, float>
                   ChiangHairLobe<BSDF_ROOT>::cuticle_angles(float                           sinThetaO,
                                          float                           cosThetaO,
                                          int                             p,
                                          bool                            absolute_cosine,
                                          const std::array<float, P_MAX>& sin2kAlpha,
                                          const std::array<float, P_MAX>& cos2kAlpha)
{
    float sinThetaOp, cosThetaOp;
    switch (p) {
        case 0:
            sinThetaOp = sinThetaO * cos2kAlpha[1] + cosThetaO * sin2kAlpha[1];
            cosThetaOp = cosThetaO * cos2kAlpha[1] - sinThetaO * sin2kAlpha[1];
            break;
        case 1:
            sinThetaOp = sinThetaO * cos2kAlpha[0] - cosThetaO * sin2kAlpha[0];
            cosThetaOp = cosThetaO * cos2kAlpha[0] + sinThetaO * sin2kAlpha[0];
            break;
        case 2:
            sinThetaOp = sinThetaO * cos2kAlpha[2] - cosThetaO * sin2kAlpha[2];
            cosThetaOp = cosThetaO * cos2kAlpha[2] + sinThetaO * sin2kAlpha[2];
            break;
        default:
            sinThetaOp = sinThetaO;
            cosThetaOp = cosThetaO;
            break;
    }
    if (absolute_cosine)
        cosThetaOp = fabsf(cosThetaOp);
    return std::make_tuple(sinThetaOp, cosThetaOp);
}

template <typename BSDF_ROOT>
BSDL_INLINE_METHOD Sample ChiangHairLobe<BSDF_ROOT>::eval_impl(const Imath::V3f& wo,
                                                               const Imath::V3f& wi) const
{
    if (!has_energy)
        return {};

    const float              sinThetaO = CLAMP(wo.z, -1.0f, 1.0f);
    const float              cosThetaO = sqrtf(1 - SQR(sinThetaO));
    const float              sinThetaI = CLAMP(wi.z, -1.0f, 1.0f);
    const float              cosThetaI = sqrtf(1 - SQR(sinThetaI));
    const float              phiI      = BSDLConfig::Fast::atan2f(wi.y, wi.x);
    const float              phi       = phiI - phiO;
    Sample                   sample    = { wi };
    std::array<float, P_MAX> sin2kAlpha, cos2kAlpha;
    auto                     sincosa = sincos_alpha(offset);
    sin2kAlpha                       = sincosa.first;
    cos2kAlpha                       = sincosa.second;
    BSDL_UNROLL()
    for (int p = 0; p <= P_MAX; ++p) {
        const float lobe_prob = cdf.pdf(p);
        if (lobe_prob <= PDF_MIN)
            continue;

        const auto [sinThetaOp, cosThetaOp] =
            cuticle_angles(sinThetaO, cosThetaO, p, true, sin2kAlpha, cos2kAlpha);

        const float lobe_pdf = Mp(cosThetaI, cosThetaOp, sinThetaI, sinThetaOp, v[p]) *
                               Np(phi, p, s[p], gammaO, gammaT);
        sample.update(ap[p], lobe_pdf, lobe_prob);
        assert(sample.pdf >= 0);
    }

    sample.roughness = Base::roughness();
    return sample;
}

template <typename BSDF_ROOT>
BSDL_INLINE_METHOD Sample
ChiangHairLobe<BSDF_ROOT>::sample_impl(const Imath::V3f& wo, const Imath::V3f& _rnd) const
{
    if (!has_energy)
        return {};

    const float sinThetaO = CLAMP(wo.z, -1.0f, 1.0f);
    const float cosThetaO = sqrtf(1 - SQR(sinThetaO));
    int         p         = 0;
    float       pdf       = 0;
    Imath::V3f  rnd       = _rnd;
    rnd.x                 = cdf.sample(rnd.x, &p, &pdf);

    std::array<float, P_MAX> sin2kAlpha, cos2kAlpha;
    auto                     sincosa = sincos_alpha(offset);
    sin2kAlpha                       = sincosa.first;
    cos2kAlpha                       = sincosa.second;

    // Both original samplers use the signed cosine; only evaluation takes its
    // absolute value after cuticle rotation.
    const auto [sinThetaOp, cosThetaOp] =
        cuticle_angles(sinThetaO, cosThetaO, p, false, sin2kAlpha, cos2kAlpha);

    constexpr auto fast_exp    = BSDLConfig::Fast::expf;
    constexpr auto fast_log    = BSDLConfig::Fast::logf;
    constexpr auto fast_cos    = BSDLConfig::Fast::cosf;
    constexpr auto fast_sincos = BSDLConfig::Fast::sincosf;
    // Sample $M_p$ to compute $\thetai$
    rnd.x           = MAX(rnd.x, 1e-5f);
    float cosTheta  = 1 + v[p] * fast_log(rnd.x + (1 - rnd.x) * fast_exp(-2 / v[p]));
    float sinTheta  = sqrtf(MAX(1 - SQR(cosTheta), 0.0f));
    float cosPhi    = fast_cos(2 * PI * rnd.y);
    float sinThetaI = -cosTheta * sinThetaOp + sinTheta * cosPhi * cosThetaOp;
    float cosThetaI = sqrtf(MAX(1 - SQR(sinThetaI), 0.0f));

    // Sample N_p to compute delta_phi
    float dphi;
    if (p < P_MAX)
        dphi = Phi(p, gammaO, gammaT) + SampleTrimmedLogistic(rnd.z, s[p]);
    else
        dphi = 2 * PI * rnd.z;
    // Compute wi from sampled hair scattering angles
    float phiI = phiO + dphi;
    float cos_phi_i, sin_phi_i;
    fast_sincos(phiI, &sin_phi_i, &cos_phi_i);

    Imath::V3f wi = { cos_phi_i * cosThetaI, sin_phi_i * cosThetaI, sinThetaI };
    return eval_impl(wo, wi);
}

template <typename BSDF_ROOT>
BSDL_INLINE_METHOD std::array<Power, P_MAX + 1>
                   ChiangHairLobe<BSDF_ROOT>::Ap(float       cosThetaO,
                              float       eta,
                              float       h,
                              const Power T,
                              float       lambda_0)
{
    std::array<Power, P_MAX + 1> ap;
    // Compute $p=0$ attenuation at initial cylinder intersection
    float cosGammaO = sqrtf(MAX(1 - h * h, 0.0f));
    float cosTheta  = cosThetaO * cosGammaO;
    float f         = fresnel_dielectric(cosTheta, eta);
    ap[0]           = Power(f, 1);

    // Compute $p=1$ attenuation term
    ap[1] = SQR(1 - f) * T;

    // Compute attenuation terms up to $p=_pMax_$
    for (int p = 2; p < P_MAX; ++p)
        ap[p] = ap[p - 1] * T * f;

    // Compute attenuation term accounting for remaining orders of scattering
    ap[P_MAX] = ap[P_MAX - 1] * f * T;
    ap[P_MAX].update([&](int i, float v) { return v / MAX(1.0f - T[i] * f, 1e-5f); },
                     lambda_0);
    for (int p = 0; p <= P_MAX; p++) {
        assert(ap[p].min(lambda_0) >= 0 && ap[p].max() <= 1);
    }
    return ap;
}

template <typename BSDF_ROOT>
BSDL_INLINE_METHOD std::pair<std::array<float, P_MAX>, std::array<float, P_MAX>>
                   ChiangHairLobe<BSDF_ROOT>::sincos_alpha(float offset)
{
    constexpr auto           fast_sin = BSDLConfig::Fast::sinf;
    std::array<float, P_MAX> sin2kAlpha, cos2kAlpha;
    sin2kAlpha[0] = fast_sin(offset);
    cos2kAlpha[0] = sqrtf(1 - SQR(sin2kAlpha[0]));
    for (int i = 1; i < P_MAX; ++i) {
        sin2kAlpha[i] = 2 * cos2kAlpha[i - 1] * sin2kAlpha[i - 1];
        cos2kAlpha[i] = SQR(cos2kAlpha[i - 1]) - SQR(sin2kAlpha[i - 1]);
    }
    return { sin2kAlpha, cos2kAlpha };
}

template <typename BSDF_ROOT>
BSDL_INLINE_METHOD std::pair<std::array<float, P_MAX + 1>, std::array<float, P_MAX + 1>>
ChiangHairLobe<BSDF_ROOT>::variances(const Data& data, const BsdfGlobals& globals)
{
    std::array<float, P_MAX + 1> v, s;
    // MaterialX supplies longitudinal variances and azimuthal logistic scales
    // directly. The artist-facing polynomial conversion is a separate node.
    v[0] = MAX(globals.regularize_roughness(data.lroughness_R), 0.001f);
    v[1] = MAX(globals.regularize_roughness(data.lroughness_TT), 0.001f);
    v[2] = MAX(globals.regularize_roughness(data.lroughness_TRT), 0.001f);
    v[3] = v[2]; // TRRT+ shares the TRT lobe parameters

    s[0] = SQRT_PI_OVER_8 * MAX(globals.regularize_roughness(data.aroughness_R), 0.001f);
    s[1] = SQRT_PI_OVER_8 * MAX(globals.regularize_roughness(data.aroughness_TT), 0.001f);
    s[2] =
        SQRT_PI_OVER_8 * MAX(globals.regularize_roughness(data.aroughness_TRT), 0.001f);
    s[3] = s[2];
    return { v, s };
}

template <typename BSDF_ROOT>
BSDL_INLINE_METHOD float ChiangHairLobe<BSDF_ROOT>::log_bessi0(float x)
{
    constexpr auto fast_log   = BSDLConfig::Fast::logf;
    constexpr auto fast_log1p = BSDLConfig::Fast::log1pf;
    float          ax         = fabsf(x);
    if (ax < 3.75f) {
        float y = SQR(x / 3.75f);
        return fast_log1p(
            y * (3.5156229f +
                 y * (3.0899424f +
                      y * (1.2067492f +
                           y * (0.2659732f + y * (0.360768e-1f + y * 0.45813e-2f))))));
    } else {
        float y = 3.75f / ax;
        return ax +
               fast_log(1 / sqrtf(ax) *
                        (0.39894228f +
                         y * (0.1328592e-1f +
                              y * (0.225319e-2f +
                                   y * (-0.157565e-2f +
                                        y * (0.916281e-2f +
                                             y * (-0.2057706e-1f +
                                                  y * (0.2635537e-1f +
                                                       y * (-0.1647633e-1f +
                                                            y * 0.392377e-2f)))))))));
    }
}

template <typename BSDF_ROOT>
BSDL_INLINE_METHOD float ChiangHairLobe<BSDF_ROOT>::bessi0_time_exp(float x,
                                                                    float exponent)
{
    constexpr auto fast_exp = BSDLConfig::Fast::expf;
    float          ax       = fabsf(x);
    if (ax < 3.75f) {
        float y = SQR(x / 3.75f);
        return fast_exp(exponent) *
               (1.0f +
                y * (3.5156229f +
                     y * (3.0899424f +
                          y * (1.2067492f + y * (0.2659732f + y * (0.360768e-1f +
                                                                   y * 0.45813e-2f))))));
    } else {
        float y = 3.75f / ax;
        return (fast_exp(ax + exponent) / sqrtf(ax)) *
               (0.39894228f + y * (0.1328592e-1f +
                                   y * (0.225319e-2f +
                                        y * (-0.157565e-2f +
                                             y * (0.916281e-2f +
                                                  y * (-0.2057706e-1f +
                                                       y * (0.2635537e-1f +
                                                            y * (-0.1647633e-1f +
                                                                 y * 0.392377e-2f))))))));
    }
}

template <typename BSDF_ROOT>
BSDL_INLINE_METHOD float ChiangHairLobe<BSDF_ROOT>::Mp(float cosThetaI,
                                                       float cosThetaO,
                                                       float sinThetaI,
                                                       float sinThetaO,
                                                       float v)
{
    constexpr auto fast_exp = BSDLConfig::Fast::expf;
    constexpr auto fast_log = BSDLConfig::Fast::logf;
    constexpr auto sinhf    = BSDLConfig::Fast::sinhf;

    float a = cosThetaI * cosThetaO / v;
    float b = sinThetaI * sinThetaO / v;
    assert(!std::isnan(a));
    assert(!std::isnan(b));
    float mp = v <= .1f
                   ? fast_exp(log_bessi0(a) - b - 1 / v + 0.6931f + fast_log(1 / (2 * v)))
                   : bessi0_time_exp(a, -b) / (sinhf(1 / v) * 2 * v);
    assert(mp == mp);
    return mp;
}

template <typename BSDF_ROOT>
BSDL_INLINE_METHOD float ChiangHairLobe<BSDF_ROOT>::Phi(int p, float gammaO, float gammaT)
{
    if (p % 2 == 0)
        return (2 * p) * gammaT - 2 * gammaO;
    else
        return (2 * p) * gammaT - 2 * gammaO - PI;
}

template <typename BSDF_ROOT>
BSDL_INLINE_METHOD float ChiangHairLobe<BSDF_ROOT>::TrimmedLogistic(float x, float s)
{
    constexpr auto fast_exp = BSDLConfig::Fast::expf;

    assert(x >= -PI);
    assert(x <= PI);
    // CDF(-pi), evaluated without forming exp(pi/s), which can overflow.
    const float e = fast_exp(-PI / s);
    const float c = e / (1 + e);
    const float y = fast_exp(-fabsf(x) / s);
    return y / (s * SQR(1 + y) * (1 - 2 * c));
}

template <typename BSDF_ROOT>
BSDL_INLINE_METHOD float
ChiangHairLobe<BSDF_ROOT>::Np(float phi, int p, float s, float gammaO, float gammaT)
{
    if (p == P_MAX)
        return ONEOVERPI * 0.5f;
    const float dphi = phi - Phi(p, gammaO, gammaT);
    if (!std::isfinite(dphi))
        return ONEOVERPI * 0.5f;
    return TrimmedLogistic(remainderf(dphi, 2 * PI), s);
}

template <typename BSDF_ROOT>
BSDL_INLINE_METHOD float ChiangHairLobe<BSDF_ROOT>::SampleTrimmedLogistic(float u,
                                                                          float s)
{
    constexpr auto fast_exp = BSDLConfig::Fast::expf;
    constexpr auto fast_log = BSDLConfig::Fast::logf;

    const float e = fast_exp(-PI / s);
    const float c = e / (1 + e);
    const float x = -s * fast_log(1 / (u * (1 - 2 * c) + c) - 1);
    assert(!std::isnan(x));
    return CLAMP(x, -PI, PI);
}

} // namespace mtx

BSDL_LEAVE_NAMESPACE
