#pragma once

#include <metal_stdlib>

/// Gives a person the color that somebody chose, and keeps what makes it look real: pores,
/// wrinkles and strands stay as much lighter or darker than the rest as they were.
struct PersonDye {
    /// What the part looks like on average, and what it shall look like.
    float3 usual;
    float3 wanted;

    static float brightness(float3 color) { return metal::dot(color, float3(0.2126, 0.7152, 0.0722)); }

    /// `around` is `own` blurred, and `growth` the color of the short hair that the picture of
    /// the skin holds: beards, and what is under the hair of the head.
    float3 skin(float3 own, float3 around, float3 growth) const {
        const float light = brightness(own) / brightness(usual);
        const float broad = brightness(around) / brightness(usual);
        const float lighter = brightness(wanted) / brightness(usual);
        const float3 hue = own / usual / metal::max(light, 1e-3);
        // Lips and other places with little brown of their own are the lightest of dark skin,
        // but a little darker and redder than the rest of light skin.
        const float bare = metal::smoothstep(1.15, 1.9, light) * metal::saturate(lighter - 1.0);
        const float even = light > 1.0 ? 1.0 + (light - 1.0) / metal::max(metal::sqrt(lighter), 1.0) : light;
        const float3 clear = wanted * metal::mix(float3(1.0), hue, 1.0 / metal::max(lighter, 1.0)) *
                             metal::mix(float3(even), float3(0.95, 0.66, 0.62), bare);
        // It is much darker than the skin around it, and wider than any wrinkle. Very dark skin
        // comes close to it, so only the darkest counts there, and only where it is not redder
        // than the rest, as the shadows around eyes and mouth are.
        const float is_light = metal::smoothstep(0.09, 0.2, brightness(usual));
        const float red = around.r * usual.g / metal::max(around.g * usual.r, 1e-4);
        const float grown = metal::smoothstep(metal::mix(0.48, 0.72, is_light), 0.34, broad) *
                            metal::max(metal::smoothstep(1.16, 1.06, red), is_light);
        return metal::mix(clear, growth * metal::clamp(light / broad, 0.5, 1.5), grown);
    }

    /// Almost black hair has next to nothing in its picture, so its strands only show in how
    /// they reflect.
    float3 hair(float3 own) const {
        const float light = metal::clamp(brightness(own) / metal::max(brightness(usual), 1e-4), 0.2, 2.0);
        const float structure = metal::saturate(0.15 + 25.0 * brightness(usual));
        return wanted * metal::mix(1.0, light, structure);
    }
};
