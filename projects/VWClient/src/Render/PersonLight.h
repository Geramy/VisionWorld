#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>

#include <metal_stdlib>

#include "Atmosphere.h"

/// The inside of cloth is as dark as the linings of tools/avatar/people/lining.py.
constant float kInsideOfCloth = 0.62;

/// What the sun and the sky do to one point of a person.
struct PersonLight {
    float3 normal;
    float3 to_eye;
    float3 sun;
    /// The share of the sun that the clouds let through.
    float sunlight;
    /// The share of the sky that the rest of the person leaves free.
    float shade;
    float roughness;

    /// What comes back from a place in the color of the place itself, and what it only mirrors.
    struct Sent {
        float3 own;
        float3 mirrored;
    };

    float3 on(float3 color, uint kind) const {
        const Sent sent = split(color, kind);
        return sent.own + sent.mirrored;
    }
    Sent split(float3 color, uint kind) const {
        switch (kind) {
            case VWPersonSkin:
                return skin(color);
            case VWPersonHair:
                return hair(color);
            case VWPersonWet:
                return wet(color);
            default:
                return cloth(color);
        }
    }

    static float3 sun_color() { return float3(1.0, 0.93, 0.80) * 1.15; }

    /// How much of the sun gets past the rest of the body: hardly any where little of
    /// the sky is seen.
    float sun_reaching() const { return sun_reaching(metal::dot(normal, sun)); }
    float sun_reaching(float towards) const {
        const float open = 2.2 * shade * shade;
        return sunlight * metal::saturate(towards + open - 0.35);
    }

    /// How much light is in a hollow that sees this share of the sky. Its own sides hand light on,
    /// the lighter they are the more, so the sockets of eyes stay bright in a light face. From
    /// "Practical Realtime Strategies for Accurate Indirect Occlusion" by Jimenez and others.
    static float3 in_hollow(float3 color, float shade) {
        const float3 own = metal::saturate(color);
        const float3 a = 2.0404 * own - 0.3324;
        const float3 b = -4.7951 * own + 0.6417;
        const float3 c = 2.7552 * own + 0.6903;
        return metal::max(float3(shade), ((shade * a + b) * shade + c) * shade);
    }

    /// What sky and grass send to this side. The sky is brightest just above the land, so
    /// faces and everything else that stands upright get more than daylight() gives.
    float3 from_around() const { return from_around(normal.y); }
    static float3 from_around(float up) {
        const float3 sky = float3(0.30, 0.38, 0.50) * (0.5 + 0.5 * up);
        const float3 low_sky = float3(0.13, 0.13, 0.12) * (1.0 - up * up);
        const float3 grass = float3(0.14, 0.16, 0.07) * (0.5 - 0.5 * up);
        return sky + low_sky + grass;
    }

    /// The mirror image of the sun, by the usual formula for rough surfaces.
    float glint(float rough, float straight) const {
        const float3 half_way = metal::normalize(sun + to_eye);
        const float facing = metal::saturate(metal::dot(normal, sun));
        const float across = metal::saturate(metal::dot(normal, half_way));
        const float a = rough * rough;
        const float spread = across * across * (a * a - 1.0) + 1.0;
        const float bell = a * a / (M_PI_F * spread * spread);
        const float bend = metal::pow(1.0 - metal::saturate(metal::dot(to_eye, half_way)), 5.0);
        const float edge = metal::max(metal::dot(normal, to_eye), 0.0) * 4.0 + 0.4;
        return bell * facing / edge * metal::mix(straight, 1.0, bend);
    }

    /// The sky and the grass, mirrored softly. In the shade it is mainly this that shows the
    /// form of dark skin, whose own color gives little light back.
    float3 sheen() const {
        const float up = metal::reflect(-to_eye, normal).y;
        const float sky = metal::saturate(0.5 + 0.5 * up / roughness);
        const float3 mirrored = metal::mix(float3(0.10, 0.13, 0.05), float3(0.46, 0.56, 0.66), sky);
        return mirrored * (0.04 + 0.21 * edge());
    }

private:
    float edge() const {
        return metal::pow(1.0 - metal::saturate(metal::dot(normal, to_eye)), 4.0);
    }

    Sent cloth(float3 color) const {
        const float facing = metal::saturate(metal::dot(normal, sun));
        const float3 light = sun_color() * facing * sun_reaching() + from_around() * shade;
        // Threads that stand up catch light at the edges.
        const float3 caught = edge() * shade * float3(0.30, 0.38, 0.50);
        return {color * (light + 0.5 * caught), 0.06 * caught};
    }

    Sent skin(float3 color) const {
        // Light goes into skin and comes out again near by, the red further than the blue. It
        // fades out slowly, as a clear end would draw a red line across the face.
        const float3 reach = float3(0.26, 0.17, 0.14);
        const float towards = metal::dot(normal, sun);
        const float3 facing = (towards + metal::sqrt(towards * towards + reach * reach)) * 0.5;
        const float3 deep = in_hollow(color, shade);
        const float past = sun_reaching();
        return {color * (sun_color() * facing * past + from_around() * deep),
                sun_color() * past * (glint(0.5, 0.028) * 0.8 + glint(0.32, 0.028) * 0.2) + sheen() * shade};
    }

    Sent hair(float3 color) const {
        // Light hair hands the light on from strand to strand, so it is bright inside as well.
        const float passing = metal::smoothstep(0.02, 0.35, metal::dot(color, float3(0.2126, 0.7152, 0.0722)));
        const float around = metal::mix(0.25, 0.9, passing);
        const float towards = metal::dot(normal, sun);
        const float facing = metal::saturate((towards + around) / (1.0 + around));
        const float past = sun_reaching(towards + 0.6 * passing);
        const float inside = metal::mix(shade, 1.0, 0.8 * passing);
        const float3 light = sun_color() * facing * past + from_around(metal::mix(normal.y, 0.5, 0.8 * passing)) * inside;
        // Two broad shines: one of the light itself and one tinted by the strand.
        // Not on lashes, brows and stubble: they are thin cards, and would be white all over.
        const float long_hair = 1 - metal::smoothstep(0.9, 1.0, roughness);
        const float3 shine = long_hair * sun_color() * past;
        const float tinted = glint(0.6, 0.04) * 0.6;
        return {color * (light + shine * tinted), shine * (glint(0.42, 0.04) * 0.35 + 0.1 * tinted) +
                                                      long_hair * float3(0.30, 0.38, 0.50) * edge() * 0.12 * shade};
    }

    /// Eyes and teeth mirror the sky.
    Sent wet(float3 color) const {
        const float facing = metal::saturate((metal::dot(normal, sun) + 0.2) / 1.2);
        const float past = sun_reaching();
        // The pictures show them as bright as paper, but light also goes into them and is lost,
        // and lids and lashes shade them more than the rest of the face.
        const float3 lit = color * 0.6 * (sun_color() * facing * past + from_around() * shade * metal::sqrt(shade));
        const float3 mirrored = metal::reflect(-to_eye, normal);
        const float seen = 0.03 + 0.97 * metal::pow(1.0 - metal::saturate(metal::dot(normal, to_eye)), 5.0);
        return {lit, sky_color(metal::normalize(mirrored + float3(0.0, 0.2, 0.0)), sun) * seen * shade * shade +
                         sun_color() * past * glint(metal::max(roughness, 0.14), 0.04)};
    }
};
