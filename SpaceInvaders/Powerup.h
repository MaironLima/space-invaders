#pragma once
#include "Gfx.h"

enum class PowerupType
{
    None,
    Rapid,
    Triple,
    Shield
};

class PowerUp
{
public:
    gfx::Vector2f pos;
    PowerupType type;
    bool alive = true;
};
