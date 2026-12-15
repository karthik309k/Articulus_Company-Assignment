#ifndef Canvas_h
#define Canvas_h

#include <string>
#include <memory>
#ifndef NOMINMAX
#define NOMINMAX    // <windows.h>, pulled in by glut.h, must not define min/max macros
#endif
#if defined(_WIN32)
#include "glut.h"
#elif defined(__APPLE__)
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

//! Canvas represents a 2D window with built-in support for drawing points, circles and ellipses, as well as
//! receiving and processing window refresh, window resize, mouse input, and keyboard input events.
//! The canvas coordinate system origin is located in the upper left hand corner with the X axis 
//! pointing right and the Y axis pointing down.
//!
//! Changes made to the supplied skeleton (all backwards compatible):
//!  - mouse motion events while a button is held are delivered through onMouseMove() (needed for dragging);
//!  - setLineWidth() selects the pen used by drawCircle() and drawEllipse();
//!  - drawPoint() and drawCircle() take real valued coordinates, and drawEllipse() was added;
//!  - circles are tessellated with as many segments as their size needs, so large circles stay round;
//!  - drawing positions pixel (x,y) at its centre in both axes (the skeleton was one pixel off vertically).
class Canvas
{
public:
    //! Default destructor.
    virtual ~Canvas();
    //! Create a canvas of a specific initial size displaying the given text string in the title bar.
    //! \param width    Initial canvas width in pixels.
    //! \param height   Initial canvas height in pixels.
    //! \param title    Canvas title string.
    void create(GLuint width, GLuint height, const std::string& title);
    //! Receive window resize events.
    //! \param width    New window width in pixels.
    //! \param height   New window height in pixels.
    void reshape(GLuint width, GLuint height);
    //! Receive a window refresh event and redraw the entire canvas.
    virtual void display() = 0;
    //! Receive and process keyboard input events.
    //! \param key      Keyboard character.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;
    //! Receive and process mouse input events.
    //! \param button   Which mouse button the event is generated for,
    //!                 one of GLUT_LEFT_BUTTON, GLUT_MIDDLE_BUTTON, or GLUT_RIGHT_BUTTON.
    //! \param state    Mouse button state, one of GLUT_UP or GLUT_DOWN.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    //! Receive mouse movement events that occur while a mouse button is held down (dragging).
    //! The default implementation ignores them.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseMove(int x, int y);
    //! Access the singleton canvas instance.
    static Canvas& GetInstance();
protected:
    //! Default constructor, protected for singleton object.
    Canvas();
    //! Disable copy constructor for singleton object.
    Canvas(const Canvas&) = delete;
    //! Disable assignment operator for singleton object.
    Canvas& operator=(const Canvas&) = delete;
    //! Trigger a window refresh event to redraw the canvas.
    void refresh();
    //! Clear the canvas to the background color.
    void clear();
    //! Show the canvas on the screen.
    void swapBuffers();
    //! Select the width of the pen used for the curves drawn from now on.
    //! \param width    Line width in pixels.
    void setLineWidth(GLfloat width);
    //! Draw a point on the canvas at the specified location using the given RGB color.
    //! \param cx       Point center X coordinate in pixels.
    //! \param cy       Point center Y coordinate in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawPoint(double cx, double cy, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle on the canvas at the specified location with the given radius and RGB color.
    //! \param cx       Circle center X coordinate in pixels.
    //! \param cy       Circle center Y coordinate in pixels.
    //! \param radius   Circle radius in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawCircle(double cx, double cy, double radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw an ellipse on the canvas.
    //! \param cx       Ellipse center X coordinate in pixels.
    //! \param cy       Ellipse center Y coordinate in pixels.
    //! \param semiAxisU Semi-axis length in pixels along the direction given by rotation.
    //! \param semiAxisV Semi-axis length in pixels perpendicular to that direction.
    //! \param rotation Angle in radians of the U axis measured from the canvas X axis towards the canvas Y axis.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawEllipse(double cx, double cy, double semiAxisU, double semiAxisV, double rotation,
                     GLubyte red, GLubyte green, GLubyte blue);
    //! Set the singleton canvas instance.
    static void SetInstance(Canvas* instance);
protected:
    GLuint _width;
    GLuint _height;
    static std::unique_ptr<Canvas> _instance;
private:
    //! Emit the OpenGL vertex for a canvas position (pixel centre convention, Y flipped).
    void emitVertex(double x, double y) const;
};

#endif // Canvas_h
