#include <iostream>
#include "FitCanvas.h"

int main(int argc, char** argv)
{
    // Initialize GLUT with command line arguments
    glutInit(&argc, argv);
    // Create the canvas for problem 2
    FitCanvas* canvas = new FitCanvas();
    canvas->create(GridCanvas::DefaultWindowSize, GridCanvas::DefaultWindowSize, "Problem 2 - Best fit circle / ellipse");
    std::cout << "Left click: select / deselect a point.   G: best fit circle.   E: best fit ellipse (extra credit).\n"
              << "C: clear.   ESC: quit." << std::endl;
    // Run the GLUT event loop
    glutMainLoop();
    return 0;
}
