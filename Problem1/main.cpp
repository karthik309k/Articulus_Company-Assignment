#include <iostream>
#include "RasterizerCanvas.h"

int main(int argc, char** argv)
{
    // Initialize GLUT with command line arguments
    glutInit(&argc, argv);
    // Create the canvas for problem 1
    RasterizerCanvas* canvas = new RasterizerCanvas();
    canvas->create(GridCanvas::DefaultWindowSize, GridCanvas::DefaultWindowSize, "Problem 1 - Circle rasterizer");
    std::cout << "Press the left mouse button to set the circle center, drag to set its radius, release to rasterize.\n"
              << "ESC quits." << std::endl;
    // Run the GLUT event loop
    glutMainLoop();
    return 0;
}
