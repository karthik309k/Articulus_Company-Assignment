#ifndef Style_h
#define Style_h

//! \file Style.h
//! Every colour and pen width used by the programs, in one place (no magic numbers in drawing code).

//! An RGB colour with components in the range 0-255.
struct Color
{
    unsigned char red;
    unsigned char green;
    unsigned char blue;
};

namespace Style
{
    static const Color Gray = { 127, 127, 127 };   //!< Grid point that is not selected.
    static const Color Blue = { 0, 0, 255 };       //!< Selected / highlighted grid point, user circle.
    static const Color Red  = { 255, 0, 0 };       //!< Derived curves (inner/outer circles, best fits).

    static const float ThinPen  = 1.3f;            //!< Line width in pixels of a thin pen.
    static const float ThickPen = 3.5f;            //!< Line width in pixels of a thick pen.
}

#endif // Style_h
