#include "Simulator.hpp"

#include "visualizer/bitmap.hpp"
#include "visualizer/GifFile.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <ostream>
#include <string>
#include <vector>

// Private helper methods.
Location Simulator::loc_from_direction(Location loc, Direction dir)
{
  Location newloc = loc;
  switch (dir)
  {
  case LEFT:
    newloc.col--;
    break;
  case UP:
    newloc.row--;
    break;
  case RIGHT:
    newloc.col++;
    break;
  case DOWN:
    newloc.row++;
  }
  return newloc;
}

// True if loc is inside the grid
bool Simulator::inside(Location loc) const
{
  return loc.row >= 0 && loc.col >= 0 && loc.row < size() && loc.col < size();
}

// Photosynthesizes, or grows a new acorn in the first empty direction
void Simulator::update_acorn(Location loc)
{
  Agent *a = simgrid.get_cell(loc);
  // not enough energy, so just photosynthesize
  if (!(*a).can_act())
  {
    (*a).energize(0);
    return;
  }
  for (int i = 0; i < Acorn::MOVES; i++)
  {
    Location target = loc_from_direction(loc, (*a).action());
    if (inside(target) && get_type(target) == NONE)
    {
      // grow, then pay energy and update the direction
      set(target, ACORN);
      (*a).act();
      return;
    }
    (*a).next_action();
  }
}

// Removes a dead squirrel, otherwise moves (and eats an acorn) and pays energy
void Simulator::update_squirrel(Location loc)
{
  Agent *s = simgrid.get_cell(loc);
  // 0 energy, the squirrel is removed
  if (!(*s).can_act())
  {
    remove(loc);
    return;
  }
  for (int i = 0; i < Squirrel::MOVES; i++)
  {
    Location target = loc_from_direction(loc, (*s).action());
    if (inside(target) && get_type(target) == NONE)
    {
      simgrid.move(loc, target);
      break;
    }
    if (inside(target) && get_type(target) == ACORN)
    {
      // eat the acorn, then move into its cell
      (*s).energize((*simgrid.get_cell(target)).get_energy());
      remove(target);
      simgrid.move(loc, target);
      break;
    }
    (*s).next_action();
  }
  // pay energy and update the direction, even when stuck
  (*s).act();
}

// Removes a dead fox, otherwise moves (and eats a squirrel) and pays energy
void Simulator::update_fox(Location loc)
{
  Agent *f = simgrid.get_cell(loc);
  // 0 energy, the fox is removed
  if (!(*f).can_act())
  {
    remove(loc);
    return;
  }
  for (int i = 0; i < Fox::MOVES; i++)
  {
    Location target = loc_from_direction(loc, (*f).action());
    if (inside(target) && get_type(target) == NONE)
    {
      simgrid.move(loc, target);
      break;
    }
    if (inside(target) && get_type(target) == SQUL)
    {
      // eat the squirrel, then move into its cell
      (*f).energize((*simgrid.get_cell(target)).get_energy());
      remove(target);
      simgrid.move(loc, target);
      break;
    }
    (*f).next_action();
  }
  // pay energy and update the direction, even when stuck
  (*f).act();
}

// Public methods.
Simulator::Simulator()
{
}

Simulator::Simulator(int start_size)
{
  simgrid.resize(start_size); // Grid::resize throws std::invalid_argument for an invalid size.
}

int Simulator::size() const
{
  return simgrid.get_size();
}

// Returns the type of the agent at loc, or NONE if empty
AgentType Simulator::get_type(Location loc) const
{
  // empty cell
  if (simgrid.get_cell(loc) == nullptr)
  {
    return NONE;
  }
  return (*simgrid.get_cell(loc)).get_type();
}

// Creates a new agent of atype at loc if the cell is empty
bool Simulator::set(Location loc, AgentType atype)
{
  if (atype == NONE || simgrid.get_cell(loc) != nullptr)
  {
    return false;
  }
  if (atype == ACORN)
  {
    simgrid.set_cell(loc, new Acorn());
  }
  else if (atype == SQUL)
  {
    simgrid.set_cell(loc, new Squirrel());
  }
  else
  {
    simgrid.set_cell(loc, new Fox());
  }
  return true;
}

// True if there are no squirrels or foxes left
bool Simulator::done() const
{
  for (int r = 0; r < size(); r++)
  {
    for (int c = 0; c < size(); c++)
    {
      AgentType t = get_type(Location{r, c});
      if (t == SQUL || t == FOX)
      {
        return false;
      }
    }
  }
  return true;
}

bool Simulator::remove(Location loc)
{
  if (get_type(loc) == NONE)
  {
    return false;
  }
  simgrid.set_cell(loc, nullptr);
  return true;
}

void Simulator::clear()
{
  simgrid.clear();
}

bool Simulator::energize(Location loc, int energy)
{
  if (simgrid.get_cell(loc) == nullptr)
  {
    return false;
  }
  simgrid.get_cell(loc)->energize(energy);
  return true;
}

void Simulator::update()
{
  int size = simgrid.get_size();
  for (int r = 0; r < size; r++)
  {
    for (int c = 0; c < size; c++)
    {
      Location loc{r, c};
      AgentType type = get_type(loc);
      switch (type)
      {
      case ACORN:
        update_acorn(loc);
        break;
      case SQUL:
        update_squirrel(loc);
        break;
      case FOX:
        update_fox(loc);
        break;
      case NONE:
        break;
      }
    }
  }
}

bool Simulator::export_image(std::string outfile)
{
  int size = simgrid.get_size();
  // same cell size and digit size as export_animation, so the picture matches the GIF
  int cell = (size <= 10) ? 56 : (size <= 16) ? 40
                                              : 20;
  int digit = (size <= 10) ? 3 : (size <= 16) ? 2
                                              : 0;
  int side = size * cell;
  Canvas img(side, side);

  for (int r = 0; r < size; r++)
  {
    for (int c = 0; c < size; c++)
    {
      int x0 = c * cell, y0 = r * cell;
      img.fill(x0, y0, cell, cell, (r + c) % 2 == 0 ? GRASS_A : GRASS_B);

      AgentType type = get_type(Location{r, c});
      if (type == NONE)
      {
        continue;
      }
      // paint the agent's shape pixel by pixel, (dx, dy) measured from the cell center
      int h = cell * 3 / 7;
      for (int dy = -h; dy <= h; dy++)
      {
        for (int dx = -h; dx <= h; dx++)
        {
          bool inside = false;
          Color color = ACORN_C;
          if (type == ACORN)
          {
            inside = dx * dx + dy * dy <= (h - 3) * (h - 3);
          }
          else if (type == SQUL)
          {
            inside = true;
            color = SQUL_C;
          }
          else
          {
            inside = 4 * std::abs(dx) <= 3 * (h - dy); // triangle, wide at the top
            color = FOX_C;
          }
          if (inside)
          {
            img.set(x0 + cell / 2 + dx, y0 + cell / 2 + dy, color);
          }
        }
      }
      if (digit > 0)
      {
        int energy = simgrid.get_cell(Location{r, c})->get_energy();
        img.number(energy, x0 + cell / 2, y0 + cell / 2 - (type == FOX ? 2 * digit : 0), digit);
      }
    }
  }

  // the vector owns the pixels and frees them on every path out of this function
  std::vector<RGBPIXEL> pixels(std::size_t(side) * side);
  const uint8_t *rgba = img.data();
  for (std::size_t i = 0; i < pixels.size(); i++)
  {
    pixels[i] = RGBPIXEL{rgba[4 * i + 2], rgba[4 * i + 1], rgba[4 * i]};
  }

  return export_bmp(RGBIMAGEDATA{pixels.data(), side, side}, outfile);
}

/*
Animation export (provided, no changes needed).

  si.export_animation("my_run", 10);      // writes my_run.gif next to your test executable (build folder)
  si.export_animation("my_run", 10, 25);  // same, but 4 frames per second

The GIF shows tick 0 (the grid as it is now) and then one frame after each update, so steps + 1 frames.
The tick number is in the top-left corner and every agent shows its current energy:
  gold circle = Acorn, blue square = Squirrel, red triangle = Fox
Advances the simulation by steps ticks. To animate and keep testing from the same starting point,
build a second Simulator the same way.
*/
bool Simulator::export_animation(std::string outfile, int steps, int delay)
{
  int size = simgrid.get_size();
  if (outfile.empty() || steps < 0 || delay < 1 || delay > MAX_GIF_DELAY || size > MAX_GIF_GRID)
  {
    return false;
  }
  // pixels per cell and size of the energy digits; grids above 16x16 show no numbers
  int cell = (size <= 10) ? 56 : (size <= 16) ? 40
                                              : 20;
  int digit = (size <= 10) ? 3 : (size <= 16) ? 2
                                              : 0;
  int bar = 24; // height of the top bar with the tick number
  int width = size * cell, height = size * cell + bar;

  GifFile gif(outfile + ".gif", width, height, delay);
  if (!gif.is_open())
  {
    return false;
  }

  Canvas img(width, height);
  for (int tick = 0; tick <= steps; tick++)
  {
    img.fill(0, 0, width, bar, TOP_BAR);
    img.number(tick, 6 + 4 * int(std::to_string(tick).size()), bar / 2, 2);

    for (int r = 0; r < size; r++)
    {
      for (int c = 0; c < size; c++)
      {
        int x0 = c * cell, y0 = bar + r * cell;
        img.fill(x0, y0, cell, cell, (r + c) % 2 == 0 ? GRASS_A : GRASS_B);

        AgentType type = get_type(Location{r, c});
        if (type == NONE)
        {
          continue;
        }
        // paint the agent's shape pixel by pixel, (dx, dy) measured from the cell center
        int h = cell * 3 / 7;
        for (int dy = -h; dy <= h; dy++)
        {
          for (int dx = -h; dx <= h; dx++)
          {
            bool inside = false;
            Color color = ACORN_C;
            if (type == ACORN)
            {
              inside = dx * dx + dy * dy <= (h - 3) * (h - 3);
            }
            else if (type == SQUL)
            {
              inside = true;
              color = SQUL_C;
            }
            else
            {
              inside = 4 * std::abs(dx) <= 3 * (h - dy); // triangle, wide at the top
              color = FOX_C;
            }
            if (inside)
            {
              img.set(x0 + cell / 2 + dx, y0 + cell / 2 + dy, color);
            }
          }
        }
        if (digit > 0)
        {
          int energy = simgrid.get_cell(Location{r, c})->get_energy();
          img.number(energy, x0 + cell / 2, y0 + cell / 2 - (type == FOX ? 2 * digit : 0), digit);
        }
      }
    }

    // the last frame stays on screen three times as long, so the loop is easy to follow
    if (!gif.add_frame(img, tick == steps ? 3 * delay : delay))
    {
      return false;
    }
    if (tick < steps)
    {
      update();
    }
  }

  return gif.close();
}

/*
Trace export (provided, no changes needed).

  si.export_trace(std::cout, 3);  // prints tick 0 and the 3 ticks after it (needs #include <iostream>)

This is the text version of export_animation; the frame format is described in Simulator.hpp.
The optional "visualize" build target uses it to write simulation_log.txt (see visualizer/README.txt).
*/
bool Simulator::export_trace(std::ostream &out, int steps)
{
  int size = simgrid.get_size();
  if (steps < 0 || size > MAX_GIF_GRID)
  {
    return false;
  }

  for (int tick = 0; tick <= steps; tick++)
  {
    // each line is built first and written in one piece, then flushed
    out << "TICK\t" + std::to_string(tick) + "\t" + (done() ? "1" : "0") + "\n"
        << std::flush;

    for (int r = 0; r < size; r++)
    {
      std::string line = "ROW\t" + std::to_string(r);
      for (int c = 0; c < size; c++)
      {
        char letter = '?';
        switch (get_type(Location{r, c}))
        {
        case ACORN:
          letter = 'A';
          break;
        case SQUL:
          letter = 'S';
          break;
        case FOX:
          letter = 'F';
          break;
        case NONE:
          letter = '.';
          break;
        }
        line += '\t';
        line += letter;
        // "?" marks an agent type with no agent stored in the cell
        if (letter != '.')
        {
          Agent *agent = simgrid.get_cell(Location{r, c});
          line += (agent == nullptr) ? "?" : std::to_string(agent->get_energy());
        }
      }
      out << line + "\n"
          << std::flush;
    }

    if (!out)
    {
      return false;
    }
    if (tick < steps)
    {
      update();
    }
  }

  return true;
}