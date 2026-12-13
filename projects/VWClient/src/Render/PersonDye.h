#pragma once

#include <metal_stdlib>

/// Where the two irises are in the picture of the eyes, as EyePicture knows them.
struct EyePlace {
    static constexpr constant float kIris = 0.118;

    static float2 from_middle(float2 uv) {
        const float2 one = uv - float2(0.6975, 0.285);
        const float2 other = uv - float2(0.27, 0.6975);
        return metal::dot(one, one) < metal::dot(other, other) ? one : other;
    }
};

/// Gives a person the color that somebody chose, and keeps what makes it look real: pores,
/// wrinkles and strands stay as much lighter or darker than the rest as they were.
struct PersonDye {
    /// What the part looks like on average, and what it shall look like.
    float3 usual;
    float3 wanted;

    static float brightness(float3 color) { return metal::dot(color, float3(0.2126, 0.7152, 0.0722)); }

    /// `around` is `own` blurred, and `growth` the color of the short hair that the picture of
    /// the skin holds: beards, and what is under the hair of the head. `lips` is 1 on them, and
    /// `rosy` where blood shows through skin: cheeks, nose and ears.
    float3 skin(float3 own, float3 around, float3 growth, float lips, float rosy) const {
        const float light = brightness(own) / brightness(usual);
        const float broad = brightness(around) / brightness(usual);
        const float lighter = brightness(wanted) / brightness(usual);
        const float3 hue = own / usual / metal::max(light, 1e-3);
        // Lips and other places with little brown of their own are the lightest of dark skin,
        // but a little darker and redder than the rest of light skin.
        const float bare = metal::max(metal::smoothstep(1.15, 1.9, light), 0.85 * lips) * metal::saturate(lighter - 1.0);
        const float even = light > 1.0 ? 1.0 + (light - 1.0) / metal::max(metal::sqrt(lighter), 1.0) : light;
        // Without it very light skin looks like plaster, as pictures of brown skin have no such places.
        const float flush = rosy * metal::smoothstep(0.18, 0.65, brightness(wanted)) * metal::saturate(lighter - 0.8);
        const float3 clear = wanted * metal::mix(float3(1.0), float3(1.02, 0.74, 0.69), flush) *
                             metal::mix(float3(1.0), hue, 1.0 / metal::max(lighter, 1.0)) *
                             metal::mix(float3(even), float3(0.95, 0.66, 0.62), bare);
        return metal::mix(clear, growth * metal::clamp(light / broad, 0.5, 1.5), grown(around));
    }

    /// How much of a place is short hair, from 0 to 1. It is much darker than the skin around it,
    /// and wider than any wrinkle. Very dark skin comes close to it, so only the darkest counts
    /// there, and only where it is not redder than the rest, as the shadows around eyes and mouth
    /// are.
    float grown(float3 around) const {
        const float broad = brightness(around) / brightness(usual);
        const float is_light = metal::smoothstep(0.09, 0.2, brightness(usual));
        const float red = around.r * usual.g / metal::max(around.g * usual.r, 1e-4);
        // Stubble is lighter than full hair, but greyer than any skin.
        const float darkest_skin = metal::mix(0.85, 0.48, metal::smoothstep(0.72, 0.92, red));
        const float limit = metal::mix(darkest_skin, 0.72, is_light);
        return (1 - metal::smoothstep(metal::max(0.34, limit - 0.38), limit, broad)) *
               metal::max(1 - metal::smoothstep(1.06, 1.16, red), is_light);
    }

    /// Only the irises of the picture of the eyes.
    float3 eyes(float3 own, float2 uv) const {
        const float away = metal::length(EyePlace::from_middle(uv));
        const float iris = metal::smoothstep(0.034, 0.042, away) * metal::smoothstep(0.122, 0.114, away);
        const float light = metal::clamp(brightness(own) / metal::max(brightness(usual), 1e-4), 0.15, 2.5);
        const float edge = metal::mix(1.0, 0.45, metal::smoothstep(0.098, 0.116, away));
        return metal::mix(own, wanted * metal::pow(light, 0.6) * edge, iris);
    }

    /// Almost black hair has next to nothing in its picture, so its strands only show in how
    /// they reflect.
    float3 hair(float3 own) const {
        const float light = metal::clamp(brightness(own) / metal::max(brightness(usual), 1e-4), 0.2, 2.0);
        return wanted * metal::mix(1.0, light, strands());
    }

    /// How much of its picture hair keeps, from 0 to 1.
    float strands() const { return metal::saturate(0.15 + 25.0 * brightness(usual)); }
};
