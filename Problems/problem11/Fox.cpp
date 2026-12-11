#include "Fox.hpp"

const int Fox::MOVES = 4;
const int Fox::MOVE_ENERGY = 7;

// Default constructor, starts with 7 times MOVE_ENERGY at the first UP
Fox::Fox()
{
  energy = 7 * MOVE_ENERGY;
  step = 0;
}

// Energy constructor, starts with e at the first UP
Fox::Fox(int e)
{
  energy = e;
  step = 0;
}

// Returns FOX
AgentType Fox::get_type() const
{
  return FOX;
}

// Returns the current energy
int Fox::get_energy() const
{
  return energy;
}

// Adds e to the energy
void Fox::energize(int e)
{
  energy = energy + e;
}

// Returns the current direction, steps 0 to 2 are UP and step 3 is LEFT
Direction Fox::action() const
{
  if (step == 3)
  {
    return LEFT;
  }
  return UP;
}

// Moves to the next step in UP, UP, UP, LEFT and returns its direction
Direction Fox::next_action()
{
  step = (step + 1) % MOVES;
  return action();
}

// True if the energy is above 0
bool Fox::can_act() const
{
  return energy > 0;
}

// Pays MOVE_ENERGY (not below 0) and advances the direction
bool Fox::act()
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
