#include "RoundedRectShape.h"
#include <raylib.h>
#include <algorithm>

float RoundedRectShape::clampRadius(float r, gfx::Vector2f sz)
{
    return std::min(r, std::min(sz.x, sz.y) * 0.5f);
}

RoundedRectShape::RoundedRectShape(gfx::Vector2f size,
                                   float radius,
                                   std::size_t cornerPoints)
    : m_size(size), m_radius(clampRadius(radius, size)), m_points(std::max(cornerPoints, std::size_t(2)))
{
}

void RoundedRectShape::setSize(gfx::Vector2f size)
{
    m_size = size;
    m_radius = clampRadius(m_radius, size);
}

void RoundedRectShape::setCornerRadius(float radius)
{
    m_radius = clampRadius(radius, m_size);
}

void RoundedRectShape::setCornerPointCount(std::size_t points)
{
    m_points = std::max(points, std::size_t(2));
}

void RoundedRectShape::draw() const
{
    gfx::Vector2f tl = topLeft();
    ::Rectangle r{tl.x, tl.y, m_size.x * m_scale.x, m_size.y * m_scale.y};
    float minSide = std::min(r.width, r.height);
    if (minSide <= 0.f)
        return;
    // o raylib mede o arredondamento de 0 a 1 (fracao da metade do lado menor)
    float roundness = std::clamp(m_radius * 2.f / minSide, 0.f, 1.f);
    int segments = int(m_points);

    if (m_fill.a > 0)
        DrawRectangleRounded(r, roundness, segments, {m_fill.r, m_fill.g, m_fill.b, m_fill.a});
    if (m_thick > 0.f && m_outline.a > 0)
        DrawRectangleRoundedLinesEx(r, roundness, segments, m_thick,
                                    {m_outline.r, m_outline.g, m_outline.b, m_outline.a});
}
