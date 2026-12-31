// Copyright Contributors to the Open Shading Language project.
// SPDX-License-Identifier: BSD-3-Clause
// https://github.com/AcademySoftwareFoundation/OpenShadingLanguage

#pragma once

#include <array>

#include <BSDL/MTX/bsdf_chianghair_decl.h>

BSDL_ENTER_NAMESPACE

namespace spi
{

static constexpr int P_MAX = mtx::P_MAX;

// From "An Energy-Conserving Hair Reflectance Model" (Weta)
// and  "Importance Sampling for Physically-Based Hair Fiber Models" d'Eon et al
// and  "A Practical and Controllable Hair and Fur Model for Production Path
//       Tracing" (Disney)
// A physically based hair BSDF with four lobes R, TT, TRT and a fourth
// simplified sum of the remaining bounces.
template <typename BSDF_ROOT>
struct PhysicalHairLobe : public mtx::ChiangHairLobe<BSDF_ROOT> {
    using Base = mtx::ChiangHairLobe<BSDF_ROOT>;

    static constexpr LabelSet labels = { Label::GLOSSY,
                                         Label::FRONT,
                                         Label::BACK,
                                         Label::CURVE };
    struct Data {
        Imath::V3f T;
        float      IOR;
        float      offset;
        float      lroughness;
        float      troughness;
        float      aroughness;
        Imath::C3f R_tint;
        Imath::C3f TT_tint;
        Imath::C3f TRT_tint;
        Imath::C3f absorption;
        int        flags;
        float      force_eta;
        float      scattering;
        float      h; // Offset in the curve
        using lobe_type = PhysicalHairLobe<BSDF_ROOT>;
    };

    template <typename D> static typename LobeRegistry<D>::Entry entry()
    {
        static_assert(std::is_base_of<Data, D>::value); // Make no other assumptions
        using R = LobeRegistry<D>;
        return { name(),
                 { R::param(&D::T),
                   R::param(&D::IOR),
                   R::param(&D::offset),
                   R::param(&D::lroughness),
                   R::param(&D::troughness),
                   R::param(&D::aroughness),
                   R::param(&D::R_tint),
                   R::param(&D::TT_tint),
                   R::param(&D::TRT_tint),
                   R::param(&D::absorption),
                   R::param(&D::scattering),
                   R::param(&D::force_eta),
                   R::param(&D::flags),
                   R::param(&D::h, "curve_offset"),
                   R::close() } };
    }

    static constexpr float SQRT_PI_OVER_8 = 0.626657069f;

    template <typename T>
    BSDL_INLINE_METHOD PhysicalHairLobe(T*, const BsdfGlobals& globals, const Data& data);

    static constexpr const char* name() { return "physical_hair"; }
    static constexpr const char* space() { return "spi"; }

  protected:
    template <typename> friend struct HairDiffuseLobe;
    template <typename> friend struct HairSpecularLobe;

    static BSDL_INLINE_METHOD
        std::pair<std::array<float, P_MAX + 1>, std::array<float, P_MAX + 1>>
        variances(float lrough,
                  float trough,
                  float arough,
                  float scattering,
                  float cosThetaO);
    static BSDL_INLINE_METHOD float RemapLongitudinalRoughness(float lr);
    static BSDL_INLINE_METHOD float RemapAzimuthalRoughness(float ar);
};

template <typename BSDF_ROOT> struct HairDiffuseLobe : public Lobe<BSDF_ROOT> {
    using Base = Lobe<BSDF_ROOT>;

    static constexpr LabelSet labels = { Label::DIFFUSE,
                                         Label::FRONT,
                                         Label::BACK,
                                         Label::CURVE };

    struct Data {
        Imath::V3f T;
        float      IOR;
        Imath::C3f absorption;
        float      eccentricity;
        float      anisotropy;
        float      flatten_density;
        using lobe_type = HairDiffuseLobe<BSDF_ROOT>;
    };
    template <typename D> static typename LobeRegistry<D>::Entry entry()
    {
        static_assert(std::is_base_of<Data, D>::value); // Make no other assumptions
        using R = LobeRegistry<D>;
        return { name(),
                 { R::param(&D::T),
                   R::param(&D::IOR),
                   R::param(&D::absorption),
                   R::param(&D::eccentricity),
                   R::param(&D::anisotropy),
                   R::param(&D::flatten_density),
                   R::close() } };
    }

    static constexpr float MIN_ROUGH = 0.025f;

    template <typename T>
    BSDL_INLINE_METHOD HairDiffuseLobe(T*, const BsdfGlobals& globals, const Data& data);

    BSDL_INLINE_METHOD Power     albedo_impl() const { return color; }
    static constexpr const char* name() { return "hair_diffuse"; }
    static constexpr const char* space() { return "spi"; }

    BSDL_INLINE_METHOD Sample eval_impl(const Imath::V3f& wo, const Imath::V3f& wi) const;
    BSDL_INLINE_METHOD Sample sample_impl(const Imath::V3f& wo,
                                          const Imath::V3f& rnd) const;

  private:
    static BSDL_INLINE_METHOD float ecc2longrough(float ecc, float aniso);
    static BSDL_INLINE_METHOD float ecc2s(float ecc, float aniso);
    static BSDL_INLINE_METHOD float ecc2roughness(float ecc);
    static BSDL_INLINE_METHOD float roughness2ecc(float rough, float ecc);
    static BSDL_INLINE_METHOD float albedo2absorption(float x, float g);
    static BSDL_INLINE_METHOD Power albedo2absorption(Power x, float lambda_0, float g);

    Power color;
    float eccentricity;
    float anisotropy;
};

// This BSDF comes from PhysicalHairLobe but isolating either R or TRT
template <typename BSDF_ROOT> struct HairSpecularLobe : public Lobe<BSDF_ROOT> {
    using Base = Lobe<BSDF_ROOT>;

    static constexpr LabelSet labels = { Label::GLOSSY,
                                         Label::FRONT,
                                         Label::BACK,
                                         Label::CURVE,
                                         Label::LAYER };

    struct Data : public LayeredData {
        Imath::V3f T;
        float      IOR;
        float      offset;
        float      lroughness;
        float      aroughness;
        int        trt;
        Imath::C3f tint;
        Imath::C3f absorption;
        float      force_eta;
        float      flatten_density;
        float      h; // Offset in the curve
        using lobe_type = HairSpecularLobe<BSDF_ROOT>;
    };
    template <typename D> static typename LobeRegistry<D>::Entry entry()
    {
        static_assert(std::is_base_of<Data, D>::value); // Make no other assumptions
        using R = LobeRegistry<D>;
        return { name(),
                 { R::param(&D::closure),
                   R::param(&D::T),
                   R::param(&D::IOR),
                   R::param(&D::offset),
                   R::param(&D::lroughness),
                   R::param(&D::aroughness),
                   R::param(&D::trt),
                   R::param(&D::tint),
                   R::param(&D::absorption),
                   R::param(&D::flatten_density),
                   R::param(&D::force_eta),
                   R::param(&D::h, "curve_offset"),
                   R::close() } };
    }

    template <typename T>
    BSDL_INLINE_METHOD HairSpecularLobe(T*, const BsdfGlobals& globals, const Data& data);

    static constexpr const char* name() { return "hair_specular"; }
    static constexpr const char* space() { return "spi"; }
    BSDL_INLINE_METHOD Power     albedo_impl() const { return color; }

    // Filter the BSDF under it
    BSDL_INLINE_METHOD Power filter_o(const Imath::V3f& wo) const
    {
        return Power(1 - fresnel_term, 1);
    }

    BSDL_INLINE_METHOD Sample eval_impl(const Imath::V3f& wo, const Imath::V3f& wi) const;
    BSDL_INLINE_METHOD Sample sample_impl(const Imath::V3f& wo,
                                          const Imath::V3f& _rnd) const;

    Power color;
    float long_v;                 // Variance arg for M distribution
    float azim_s;                 // Scale arg for azimuthal distribution
    float gammaO, gammaT;         // -pi/2 to pi/2 angle
    float sin2kAlpha, cos2kAlpha; // Precomputed scale rotation
    float fresnel_term;
    float phiO;
    bool  trt;
};

} // namespace spi

BSDL_LEAVE_NAMESPACE
