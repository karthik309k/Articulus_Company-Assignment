#ifndef FitCanvas_h
#define FitCanvas_h

#include "GridCanvas.h"

//! Problem 2 (and its extra credit): the user toggles grid points and asks for the best fit curve.
//!   left click  toggle the grid point under the cursor between gray and blue
//!   G           show the circle that best fits the blue points
//!   E           show the ellipse that best fits the blue points (extra credit)
//!   C           return the grid to its original state
//!   ESC         quit
//! A fitted curve is hidden as soon as the selection changes, since it would no longer match it.
class FitCanvas : public GridCanvas
{
public:
    FitCanvas();
    virtual ~FitCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
private:
    enum Fit { NoFit, CircleFit, EllipseFit };
    //! Fit a circle to the blue points and display it (or report why that is impossible).
    void showCircle();
    //! Fit an ellipse to the blue points and display it (or report why that is impossible).
    void showEllipse();
    //! Return the grid to its original state and hide any fit.
    void reset();

    Fit _fit;
    Circle2D _circle;       // valid when _fit == CircleFit, in grid space
    Ellipse2D _ellipse;     // valid when _fit == EllipseFit, in grid space
};

#endif // FitCanvas_h
