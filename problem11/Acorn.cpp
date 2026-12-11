#include "Acorn.hpp"

const int Acorn::PHOTO_ENERGY = 5;
const int Acorn::GROW_ENERGY = 20;
const int Acorn::MOVES = 4;

// Default constructor, starts with PHOTO_ENERGY facing LEFT
Acorn::Acorn()
{
    energy = PHOTO_ENERGY;
    dir = LEFT;
}

// Energy constructor, starts with e facing LEFT
Acorn::Acorn(int e)
{
    energy = e;
    dir = LEFT;
}

// Returns ACORN
AgentType Acorn::get_type() const
{
    return ACORN;
}

// Returns the current energy
int Acorn::get_energy() const
{
    return energy;
}

// Adds PHOTO_ENERGY plus e to the energy
void Acorn::energize(int e)
{
    energy = energy + PHOTO_ENERGY + e;
}

// Returns the current growth direction
Direction Acorn::action() const
{
    return dir;
}

// Moves to the next direction in LEFT, UP, RIGHT, DOWN and returns it
Direction Acorn::next_action()
{
    if (dir == LEFT)
    {
        dir = UP;
    }
    else if (dir == UP)
    {
        dir = RIGHT;
    }
    else if (dir == RIGHT)
    {
        dir = DOWN;
    }
    else
    {
        dir = LEFT;
    }
    return dir;
}

// True if there is enough energy to grow
bool Acorn::can_act() const
{
    return energy >= GROW_ENERGY;
}

// Pays GROW_ENERGY and advances the direction if it can grow
bool Acorn::act()
{
    if (!can_act())
    {
        return false;
    }
    energy = energy - GROW_ENERGY;
    next_action();
    return true;
}
