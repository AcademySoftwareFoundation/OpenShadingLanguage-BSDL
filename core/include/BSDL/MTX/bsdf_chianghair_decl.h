// Copyright Contributors to the Open Shading Language project.
// SPDX-License-Identifier: BSD-3-Clause
// https://github.com/AcademySoftwareFoundation/OpenShadingLanguage

#pragma once

#include <array>

#include <BSDL/bsdf_decl.h>
#include <BSDL/cdf_decl.h>

BSDL_ENTER_NAMESPACE

namespace mtx
{

static constexpr int P_MAX = 3;

// From "An Energy-Conserving Hair Reflectance Model" (Weta)
// and  "Importance Sampling for Physically-Based Hair Fiber Models" d'Eon et al
// and  "A Practical and Controllable Hair and Fur Model for Production Path
//       Tracing" (Disney)
// A physically based hair BSDF with four lobes R, TT, TRT and a fourth
// simplified sum of the remaining bounces.
template <typename BSDF_ROOT> struct ChiangHairLobe : public Lobe<BSDF_ROOT> {
    using Base = Lobe<BSDF_ROOT>;

    static constexpr LabelSet labels = { Label::GLOSSY,
                                         Label::FRONT,
                                         Label::BACK,
                                         Label::CURVE };
    struct Data {
        Imath::V3f N;
        Imath::V3f T;
        Imath::C3f R_tint;
        Imath::C3f TT_tint;
        Imath::C3f TRT_tint;
        float      IOR;
        float      lroughness_R;
        float      lroughness_TT;
        float      lroughness_TRT;
        float      aroughness_R;
        float      aroughness_TT;
        float      aroughness_TRT;
        float      cuticle_angle;
        Imath::C3f absorption;
        float      h; // Offset in the curve
        using lobe_type = ChiangHairLobe<BSDF_ROOT>;
    };

    template <typename D> static typename LobeRegistry<D>::Entry entry()
    {
        static_assert(std::is_base_of<Data, D>::value); // Make no other assumptions
        using R = LobeRegistry<D>;
        return { name(),
                 { R::param(&D::N),
                   R::param(&D::T),
                   R::param(&D::R_tint),
                   R::param(&D::TT_tint),
                   R::param(&D::TRT_tint),
                   R::param(&D::IOR),
                   R::param(&D::lroughness_R),
                   R::param(&D::lroughness_TT),
                   R::param(&D::lroughness_TRT),
                   R::param(&D::aroughness_R),
                   R::param(&D::aroughness_TT),
                   R::param(&D::aroughness_TRT),
                   R::param(&D::cuticle_angle),
                   R::param(&D::absorption),
                   R::param(&D::h, "curve_offset"),
                   R::close() } };
    }

    static constexpr float SQRT_PI_OVER_8 = 0.626657069f;

    template <typename T>
    BSDL_INLINE_METHOD ChiangHairLobe(T*, const BsdfGlobals& globals, const Data& data);

    static constexpr const char* name() { return "chiang_hair_bsdf"; }
    static constexpr const char* space() { return "mtx"; }

    BSDL_INLINE_METHOD Sample eval_impl(const Imath::V3f& wo, const Imath::V3f& wi) const;
    BSDL_INLINE_METHOD Sample sample_impl(const Imath::V3f& wo,
                                          const Imath::V3f& _rnd) const;

    BSDL_INLINE_METHOD StaticCdf<P_MAX + 1> lobe_cdf() const;

    static BSDL_INLINE_METHOD std::array<Power, P_MAX + 1>
    Ap(float cosThetaO, float eta, float h, const Power T, float lambda_0);
    static BSDL_INLINE_METHOD
        std::pair<std::array<float, P_MAX>, std::array<float, P_MAX>>
        sincos_alpha(float offset);
    static BSDL_INLINE_METHOD
        std::pair<std::array<float, P_MAX + 1>, std::array<float, P_MAX + 1>>
        variances(const Data& data, const BsdfGlobals& globals);
    static BSDL_INLINE_METHOD float log_bessi0(float x);
    static BSDL_INLINE_METHOD float bessi0_time_exp(float x, float exponent);
    static BSDL_INLINE_METHOD float
    Mp(float cosThetaI, float cosThetaO, float sinThetaI, float sinThetaO, float v);
    static BSDL_INLINE_METHOD float Phi(int p, float gammaO, float gammaT);
    static BSDL_INLINE_METHOD float TrimmedLogistic(float x, float s);
    static BSDL_INLINE_METHOD float
    Np(float phi, int p, float s, float gammaO, float gammaT);
    static BSDL_INLINE_METHOD float SampleTrimmedLogistic(float u, float s);

    std::array<Power, P_MAX + 1> ap;
    std::array<float, P_MAX + 1> v, s;
    // These are for angles from -pi/2 to pi/2
    float gammaO, gammaT;
    float phiO;
    float offset;
    bool  has_energy = false;
};

} // namespace mtx

BSDL_LEAVE_NAMESPACE
