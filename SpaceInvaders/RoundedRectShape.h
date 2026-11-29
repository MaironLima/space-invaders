#pragma once
#include "Gfx.h"
#include <cstddef>

class RoundedRectShape : public gfx::Shape
{
public:
    explicit RoundedRectShape(gfx::Vector2f size = {100.f, 40.f},
                              float radius = 8.f,
                              std::size_t cornerPoints = 10u);

    void setSize(gfx::Vector2f size);
    void setCornerRadius(float radius);
    void setCornerPointCount(std::size_t points);

    gfx::Vector2f getSize() const { return m_size; }
    float getCornerRadius() const { return m_radius; }
    std::size_t getCornerPointCount() const { return m_points; }

    void draw() const;

private:
    gfx::Vector2f m_size;
    float m_radius;
    std::size_t m_points;

    static float clampRadius(float r, gfx::Vector2f sz);
};
