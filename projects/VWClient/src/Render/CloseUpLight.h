#pragma once

#include <metal_stdlib>

#include "Atmosphere.h"
#include "PersonLight.h"

/// One point of skin as it is seen from arm's length.
struct CloseUpSkin {
    /// With pores and fine lines.
    float3 relief;
    /// From 0 in a pore to a little over 1 on the skin around it, and 1 on average.
    float open;
    /// More or less blood under the skin than usual, around 0.
    float blood;
    float wet;
    float oily;
    float thin;
};

/// What PersonLight does, for people so near that skin and eyes need more.
struct CloseUpLight {
    PersonLight light;

    float3 skin(float3 own, CloseUpSkin skin) const {
        // Blood shows most through light skin.
        const float clear = 0.8 + 1.4 * metal::saturate(own.g);
        const float3 color = own * (1.0 + skin.blood * clear * float3(0.10, -0.16, -0.14)) *
                             metal::mix(0.86, 1.0, skin.open);
        PersonLight shine = light;
        shine.normal = skin.relief;
        // Red light wanders furthest inside the skin, so it shows the least of the relief.
        const float3 towards = metal::mix(float3(metal::dot(skin.relief, light.sun)),
                                          float3(metal::dot(light.normal, light.sun)), float3(0.70, 0.40, 0.25));
        const float3 reach = float3(0.26, 0.17, 0.14);
        const float3 facing = (towards + metal::sqrt(towards * towards + reach * reach)) * 0.5;
        const float3 deep = PersonLight::in_hollow(color, light.shade);
        const float past = light.sun_reaching();
        float3 lit = color * (PersonLight::sun_color() * facing * past +
                              PersonLight::from_around(metal::mix(skin.relief.y, light.normal.y, 0.5)) * deep);
        lit += shining_through(own, skin.thin);

        const float film = metal::mix(0.95, 1.7, skin.oily) * skin.open;
        const float dull = shine.glint(0.52, 0.028) * film;
        const float bright = shine.glint(metal::mix(0.36, 0.22, skin.wet), 0.028) * metal::mix(0.35 * film, 1.3, skin.wet);
        lit += PersonLight::sun_color() * past * (dull + bright);
        return lit + shine.sheen() * light.shade * metal::mix(film, 1.6, skin.wet);
    }

    /// `dome` is how the clear front of the eye is tilted, and `lid` from 0 to 1 how much the
    /// upper lid and its lashes shade this place.
    float3 eye(float3 color, float3 dome, float over_iris, float lid) const {
        PersonLight glass = light;
        glass.normal = dome;
        const float past = light.sun_reaching();
        const float under_lid = 1.0 - 0.75 * lid;
        const float lidded = light.shade * metal::sqrt(light.shade) * under_lid;
        const float facing = metal::saturate((metal::dot(light.normal, light.sun) + 0.3) / 1.3);
        float3 lit = color * metal::mix(0.72, 0.66, over_iris) *
                     (PersonLight::sun_color() * facing * past * under_lid + light.from_around() * lidded);
        const float3 mirrored = metal::reflect(-light.to_eye, dome);
        const float seen = 0.04 + 0.96 * metal::pow(1.0 - metal::saturate(metal::dot(dome, light.to_eye)), 5.0);
        const float up = metal::smoothstep(-0.45, 0.55, mirrored.y);
        const float3 sky = metal::mix(float3(0.10, 0.13, 0.05), float3(0.62, 0.74, 0.84), up);
        // The brightest of the sky around the sun, and the sun itself, are what makes an eye alive.
        const float near_sun = metal::saturate(metal::dot(mirrored, light.sun));
        const float glow = light.sunlight * metal::pow(near_sun, 40.0) * 5.0;
        lit += (sky + PersonLight::sun_color() * glow) * seen * lidded;
        return lit + PersonLight::sun_color() * light.sunlight * under_lid *
                         metal::min(glass.glint(0.16, 0.05), 3.0);
    }

private:
    /// Ears glow a little when the sun is behind them.
    float3 shining_through(float3 own, float thin) const {
        const float behind = metal::saturate(0.25 - metal::dot(light.normal, light.sun));
        const float towards = metal::saturate(0.4 - metal::dot(light.to_eye, light.sun));
        // Cheeks are a little thin too, but light comes out of ears only.
        return PersonLight::sun_color() * light.sunlight * thin * thin * thin * behind * towards *
               (own * float3(0.15, 0.06, 0.04) + float3(0.015, 0.002, 0.001));
    }
};
