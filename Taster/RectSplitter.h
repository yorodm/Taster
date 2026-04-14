#include "IGraphicsStructs.h"

using namespace iplug;
using namespace igraphics;

#if IPLUG_EDITOR
class RectSplitter
{
public:
  RectSplitter(const IRECT& r)
  : mRemaining(r) {}

  IRECT TakeLeft(float frac)
  {
    IRECT slice = mRemaining.FracRectHorizontal(frac);
    mRemaining = mRemaining.GetReducedFromLeft(slice.W());
    return slice;
  }

  IRECT TakeRight(float frac)
  {
    IRECT slice = mRemaining.FracRectHorizontal(frac, true);
    mRemaining = mRemaining.GetReducedFromRight(slice.W());
    return slice;
  }

  IRECT TakeTop(float frac)
  {
    IRECT slice = mRemaining.FracRectVertical(frac, true);
    mRemaining = mRemaining.GetReducedFromTop(slice.H());
    return slice;
  }

  IRECT TakeBottom(float frac)
  {
    IRECT slice = mRemaining.FracRectVertical(frac);
    mRemaining = mRemaining.GetReducedFromBottom(slice.H());
    return slice;
  }

  IRECT TakeRemaining()
  {
    return mRemaining;
  }

  inline float W() const {
      return mRemaining.W();
  }

  inline float H() const {
      return mRemaining.H();
  }

private:
  IRECT mRemaining;
};
#endif
