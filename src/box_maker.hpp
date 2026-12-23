#pragma once

#include "raylib.h"

class box_maker
{
public:
  box_maker (int a_area, int a_margin) : p_area (a_area), p_margin (a_margin) {}

  int
  area () const
  {
    return p_area;
  }
  
  int
  margin () const
  {
    return p_margin;
  }
  
  int
  cell () const
  {
    return 2 * margin () + area ();
  }
  

  Rectangle
  make_box (int col, int row, int ncols, int nrows) const
  {
    return Rectangle {
      .x = (float)margin () + col * cell (),
      .y = (float)margin () + row * cell (),
      .width = (float)cell () * ncols - 2 * margin (),
      .height =(float)cell () * nrows - 2 * margin ()
    };
  }
  
private:
  int p_area;
  int p_margin;
};
