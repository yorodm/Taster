#include "IGraphicsStructs.h"

using namespace iplug;
using namespace igraphics;

#if IPLUG_EDITOR

/**
 * A utility class for progressively dividing a rectangular area into sub-regions.
 *
 * Each TakeXXX() method consumes a portion of the remaining area and returns
 * the sliced rectangle. After each call, the internal remaining rectangle shrinks
 * so that subsequent calls operate on what is left.
 *
 * IMPORTANT: All fractional parameters are in the range [0.0, 1.0] representing
 * a percentage of the *current remaining* area — NOT absolute pixel values.
 *
 * Common mistakes to avoid:
 *   WRONG:  splitter.TakeTop(300.f);          // 300 pixels – will break!
 *   RIGHT:  splitter.TakeTop(0.4f);            // 40% of remaining height
 *
 * If you have a pixel dimension and need a fraction, compute it yourself:
 *   float pixelH = 300.f;
 *   float frac = pixelH / splitter.H();
 *   splitter.TakeTop(frac);
 *
 * Usage example:
 *   RectSplitter splitter(bounds);
 *   IRECT topArea    = splitter.TakeTop(0.4f);       // Top 40%
 *   IRECT bottomArea = splitter.TakeRemaining();     // Everything else
 *
 *   RectSplitter topSplit(topArea);
 *   IRECT leftPanel  = topSplit.TakeLeft(0.6f);      // Left 60% of top area
 *   IRECT rightPanel = topSplit.TakeRemaining();     // Remaining 40% of top area
 */
class RectSplitter
{
public:
  explicit RectSplitter(const IRECT& r)
  : mRemaining(r) {}

  /**
   * Slice a fraction of the remaining area from the LEFT edge.
   *
   * @param frac Fraction of the remaining width to take from the left [0.0–1.0].
   *             Example: 0.6 takes 60% of the current width.
   * @return The left-sliced rectangle. The internal remaining area shrinks.
   */
  IRECT TakeLeft(float frac)
  {
    IRECT slice = mRemaining.FracRectHorizontal(frac);
    mRemaining = mRemaining.GetReducedFromLeft(slice.W());
    return slice;
  }

  /**
   * Slice a fraction of the remaining area from the RIGHT edge.
   *
   * @param frac Fraction of the remaining width to take from the right [0.0–1.0].
   *             Example: 0.3 takes 30% of the current width.
   * @return The right-sliced rectangle. The internal remaining area shrinks.
   */
  IRECT TakeRight(float frac)
  {
    IRECT slice = mRemaining.FracRectHorizontal(frac, true);
    mRemaining = mRemaining.GetReducedFromRight(slice.W());
    return slice;
  }

  /**
   * Slice a fraction of the remaining area from the TOP edge.
   *
   * @param frac Fraction of the remaining height to take from the top [0.0–1.0].
   *             Example: 0.4 takes 40% of the current height.
   * @return The top-sliced rectangle. The internal remaining area shrinks.
   */
  IRECT TakeTop(float frac)
  {
    IRECT slice = mRemaining.FracRectVertical(frac, true);
    mRemaining = mRemaining.GetReducedFromTop(slice.H());
    return slice;
  }

  /**
   * Slice a fraction of the remaining area from the BOTTOM edge.
   *
   * @param frac Fraction of the remaining height to take from the bottom [0.0–1.0].
   *             Example: 0.2 takes 20% of the current height.
   * @return The bottom-sliced rectangle. The internal remaining area shrinks.
   */
  IRECT TakeBottom(float frac)
  {
    IRECT slice = mRemaining.FracRectVertical(frac);
    mRemaining = mRemaining.GetReducedFromBottom(slice.H());
    return slice;
  }

  /**
   * Return whatever area remains after all TakeXXX() calls.
   *
   * Typically called once at the end of a split sequence.
   * After this call the internal remaining area is NOT cleared,
   * so calling it again returns the same rectangle.
   *
   * @return The remaining rectangle.
   */
  IRECT TakeRemaining()
  {
    return mRemaining;
  }

  /** @return Current remaining width in pixels (read-only, for fraction calculations). */
  inline float W() const {
      return mRemaining.W();
  }

  /** @return Current remaining height in pixels (read-only, for fraction calculations). */
  inline float H() const {
      return mRemaining.H();
  }

private:
  IRECT mRemaining;
};
#endif
