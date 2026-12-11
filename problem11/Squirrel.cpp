#include "Squirrel.hpp"

const int Squirrel::MOVES = 2;
const int Squirrel::MOVE_ENERGY = 5;

// Default constructor, starts with 4 times MOVE_ENERGY facing UP
Squirrel::Squirrel()
{
  energy = 4 * MOVE_ENERGY;
  dir = UP;
}

// Energy constructor, starts with e facing UP
Squirrel::Squirrel(int e)
{
  energy = e;
  dir = UP;
}

// Returns SQUL
AgentType Squirrel::get_type() const
{
  return SQUL;
}

// Returns the current energy
int Squirrel::get_energy() const
{
  return energy;
}

// Adds e to the energy
void Squirrel::energize(int e)
{
  energy = energy + e;
}

// Returns the current movement direction
Direction Squirrel::action() const
{
  return dir;
}

// Switches between UP and LEFT and returns the new direction
Direction Squirrel::next_action()
{
  if (dir == UP)
  {
    dir = LEFT;
  }
  else
  {
    dir = UP;
  }
  return dir;
}

// True if the energy is above 0
bool Squirrel::can_act() const
{
  return energy > 0;
}

// Pays MOVE_ENERGY (not below 0) and advances the direction
bool Squirrel::act()
{
  if (!can_act())
  {
    return false;
  }
  energy = energy - MOVE_ENERGY;
  if (energy < 0)
  {
    energy = 0;
  }
  next_action();
  return true;
}
