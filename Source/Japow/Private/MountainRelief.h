#pragma once

#include <cmath>

namespace JapowSim
{
// Add to the undisturbed surface in metres. x runs downhill from the
// summit, y is positive to skier's right. Leave the powder depth independent.
inline float MountainRelief(float x, float y)
{
    // Reflect successive drainage basins across the high saddles.
    // The fade below keeps both height and grade continuous at joins.
    if (x > 2048.f)
    {
        x -= 2048.f;
        y = -y;
    }
    y = std::remainder(y, 2048.f);
    if (!(x > 0.f && x < 2000.f && std::abs(y) < 1000.f))
    {
        return 0.f;
    }

    // Height, slope and curvature all vanish at the rim.
    const auto bump = [](float t)
    {
        const float cap = 1.f - t * t;
        return cap > 0.f ? cap * cap * cap : 0.f;
    };
    const auto ramp = [](float t)
    {
        if (t <= 0.f) return 0.f;
        if (t >= 1.f) return 1.f;
        return t * t * t * (10.f + t * (6.f * t - 15.f));
    };

    // Broad diagonal rolls with shorter wind ribs that swell and recede.
    const float bend = std::sin(0.029f * x - 0.014f * y);
    float height = 0.42f * std::sin(0.085f * x + 0.034f * y + 1.7f * bend)
                 + 0.16f * std::sin(0.19f * x - 0.048f * y) * std::sin(0.077f * y + 0.018f * x);

    // Loaded shelf, a broken line of crowns and a broad landing apron.
    height += 0.90f * ramp((x - 72.f) / 24.f) * ramp((110.f - x) / 7.f) * bump((y + 4.f) / 23.f);
    height += 0.46f * bump((x - 115.f) / 6.f) * bump((y + 5.f) / 5.f);
    height += 0.39f * bump((x - 123.f) / 5.f) * bump((y + 2.f) / 4.f);
    height += 0.45f * bump((x - 130.f) / 6.f) * bump((y + 6.f) / 6.f);
    height -= 0.52f * bump((x - 151.f) / 20.f) * bump((y + 3.f) / 24.f);

    // A winding channel with a high outside shoulder and a lower exit bank.
    const float across = y - 12.f * std::sin(0.016f * x);
    height += bump((x - 415.f) / 230.f) * (1.15f * bump((across + 12.f) / 10.f)
                                        - 1.55f * bump(across / 15.f)
                                        + 0.78f * bump((across - 14.f) / 11.f));

    // Long takeoffs, short lee faces. Both sides meet flat at the lip.
    const auto lip = [&](float dx, float dy)
    {
        return ramp(1.f + dx / 12.f) * ramp(1.f - dx / 5.f) * bump(dy / 7.f);
    };
    height += 0.88f * lip(x - 268.f, y - 26.f);
    height += 0.95f * lip(x - 733.f, y + 3.f);
    height += 0.78f * lip(x - 1525.f, y + 42.f);

    // Stagger the bumps by half a spacing. Each cell reaches zero before
    // switching to the next row or column, including on the negative y side.
    const float patch = bump((x - 985.f) / 92.f) * bump((y + 18.f) / 48.f);
    if (patch > 0.f)
    {
        const float row = std::round(x / 6.f);
        const float offset = std::remainder(y - 2.5f * row, 5.f);
        height += 0.34f * patch * bump((x - 6.f * row) / 3.f) * bump(offset / 2.5f);
    }

    // A line of snow-covered rock steps. Offset each row so a rider
    // can choose the drop or traverse onto the smoother shoulder.
    const float rowX = x - 56.f;
    const float row = std::round(rowX / 105.f);
    const float dx = rowX - 105.f * row;
    const float dy = std::remainder(y - 8.f * std::sin(row * 2.4f), 39.f);
    const float shoulder = bump(dy / 15.f);
    // The broad outer faces carry more speed. Spread the lee transition
    // across a longer landing to reduce normal acceleration at the trough.
    const float apron = ramp((std::abs(y) - 210.f) / 120.f);
    height += shoulder * (0.57f * ramp((dx + 14.f) / 13.f) * ramp((3.5f + 3.f * apron - dx) / (4.f + 3.f * apron))
                        + 0.18f * bump((dx - 12.f) / 6.f) + 0.17f * bump((dx - 21.f) / 5.f));
    height += (0.095f - 0.055f * apron) * std::sin(x * 0.57f + std::sin(y * 0.53f)) * std::cos(y * 0.54f);

    // Sheltered hollows beyond the main line.
    height -= 0.36f * bump((x - 1280.f) / 3.f) * bump((y + 32.f) / 2.5f);
    height -= 0.42f * bump((x - 1291.f) / 3.f) * bump((y + 38.f) / 3.f);

    const float fade = ramp((x - 12.f) / 32.f) * ramp((2000.f - x) / 48.f)
                     * ramp((1000.f - std::abs(y)) / 32.f);
    return height * fade * (1.f - 0.32f * apron);
}
}
