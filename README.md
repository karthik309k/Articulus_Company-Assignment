# C++ Assignment – Circle Rasterizer and Best-Fit Circle / Ellipse

This project contains two C++ graphical applications:

1. **Problem 1 – Circle Rasterizer:** Rasterizes a circle onto a discrete 2D grid.
2. **Problem 2 – Best-Fit Circle and Ellipse:** Fits a circle or ellipse to a set of selected points.

The project also includes a test suite that verifies the mathematical and geometric components.

---

## Project Structure

```text
Assignment_Solution/
│
├── Common/
│   ├── Canvas.cpp / Canvas.h
│   ├── GridCanvas.cpp / GridCanvas.h
│   ├── GridMapper.cpp / GridMapper.h
│   ├── PointGrid.cpp / PointGrid.h
│   ├── CircleRasterizer.cpp / CircleRasterizer.h
│   ├── LinearAlgebra.cpp / LinearAlgebra.h
│   ├── PointNormalizer.cpp / PointNormalizer.h
│   ├── CircleFitter.cpp / CircleFitter.h
│   ├── EllipseFitter.cpp / EllipseFitter.h
│   ├── Geometry.h
│   ├── Style.h
│   ├── glut.h
│   ├── glut32.lib
│   └── glut32.dll
│
├── Problem1/
│   ├── RasterizerCanvas.cpp
│   ├── RasterizerCanvas.h
│   ├── main.cpp
│   └── Problem1.vcxproj
│
├── Problem2/
│   ├── FitCanvas.cpp
│   ├── FitCanvas.h
│   ├── main.cpp
│   └── Problem2.vcxproj
│
├── Tests/
│   ├── tests.cpp
│   ├── Makefile
│   └── Tests.vcxproj
│
├── Assignment.sln
└── README.md
```

---

## Requirements

### Windows (Verified Environment)

The applications were successfully built and executed using:

- Windows
- Visual Studio Code
- MSYS2 UCRT64
- GCC / G++ 15.2.0
- GDB 16.3
- FreeGLUT
- OpenGL

The following packages are required in MSYS2 UCRT64:

```bash
pacman -S --needed base-devel mingw-w64-ucrt-x86_64-toolchain
pacman -S mingw-w64-ucrt-x86_64-freeglut
```

Make sure the following directory is added to your Windows PATH:

```text
C:\msys64\ucrt64\bin
```

---

## Building and Running

Open PowerShell in the project root directory:

```powershell
cd Assignment_Solution
```

### Problem 1 – Circle Rasterizer

Compile:

```powershell
g++ -std=c++11 -Wall -Wextra -pedantic -ICommon -IProblem1 Common/Canvas.cpp Common/GridCanvas.cpp Common/GridMapper.cpp Common/PointGrid.cpp Common/CircleRasterizer.cpp Problem1/RasterizerCanvas.cpp Problem1/main.cpp -lfreeglut -lopengl32 -lglu32 -o Problem1.exe
```

Run:

```powershell
.\Problem1.exe
```

### Problem 2 – Best-Fit Circle and Ellipse

Compile:

```powershell
g++ -std=c++11 -Wall -Wextra -pedantic -ICommon -IProblem2 Common/Canvas.cpp Common/GridCanvas.cpp Common/GridMapper.cpp Common/PointGrid.cpp Common/LinearAlgebra.cpp Common/PointNormalizer.cpp Common/CircleFitter.cpp Common/EllipseFitter.cpp Problem2/FitCanvas.cpp Problem2/main.cpp -lfreeglut -lopengl32 -lglu32 -o Problem2.exe
```

Run:

```powershell
.\Problem2.exe
```

---

## Running the Tests

Navigate to the Tests directory:

```powershell
cd Tests
```

Compile the test suite:

```powershell
g++ -std=c++11 -O2 -Wall -Wextra -pedantic -I../Common tests.cpp ../Common/LinearAlgebra.cpp ../Common/PointGrid.cpp ../Common/GridMapper.cpp ../Common/PointNormalizer.cpp ../Common/CircleRasterizer.cpp ../Common/CircleFitter.cpp ../Common/EllipseFitter.cpp -o tests.exe
```

Run the tests:

```powershell
.\tests.exe
```

Expected successful output ends with:

```text
63863 checks, 0 failures
```

---

## Problem 1 – Circle Rasterizer

### Description

This application allows users to draw a circle on a discrete 2D grid.

The rasterizer identifies grid cells intersected by the circle and displays the resulting rasterized circle.

### Controls

| Input | Action |
|---|---|
| Left mouse button | Select circle centre |
| Mouse drag | Set circle radius |
| Release mouse button | Rasterize the circle |
| Click again | Start a new circle |
| ESC | Exit application |

### Implementation

The rasterizer uses a row-based approach to determine which grid cells intersect the circle.

The implementation is designed to avoid brute-force testing of every cell in the grid.

Its target complexity is:

- **Time complexity:** O(N + k), where N is the number of grid rows and k is the number of reported cells.
- **Space complexity:** Proportional to the number of reported cells.

The implementation also handles special cases and boundary conditions.

---

## Problem 2 – Best-Fit Circle and Ellipse

### Description

This application allows users to select points on a 2D grid and calculate the best-fit circle or ellipse for those points.

The selected points are used as input to the fitting algorithms.

### Controls

| Input | Action |
|---|---|
| Left mouse click | Toggle a grid point |
| G | Calculate and display best-fit circle |
| E | Calculate and display best-fit ellipse |
| C | Clear all selected points |
| ESC | Exit application |

### Implementation

#### Circle Fitting

The circle-fitting implementation uses:

1. Kåsa algebraic circle fitting to obtain an initial estimate.
2. Levenberg–Marquardt refinement to improve the fitted circle.

A circle requires at least three non-collinear points.

#### Ellipse Fitting

The ellipse-fitting implementation uses the Halíř–Flusser method for numerically stable direct least-squares ellipse fitting.

An ellipse requires at least five suitable points.

The fitting algorithms use point normalization and linear algebra utilities to improve numerical stability.

---

## Algorithms and Technical Details

### Grid Mapping

The grid-mapping component converts between screen coordinates and logical grid coordinates.

It handles the relationship between mouse input, grid positions, and the graphical display.

### Point Grid

The point-grid component manages the collection of selected grid points and supports point insertion, removal, and lookup.

### Linear Algebra

The linear algebra utilities provide the mathematical operations required by the fitting algorithms.

### Point Normalization

Point normalization improves numerical conditioning before geometric fitting calculations.

### Circle Fitter

The circle fitter combines an algebraic initial estimate with nonlinear refinement.

### Ellipse Fitter

The ellipse fitter uses a direct least-squares approach based on the Halíř–Flusser method.

---

## Verification and Testing

The mathematical components were tested using the included automated test suite.

### Test Results

```text
linear algebra
grid mapper
point grid
rasterizer vs brute force (random circles)
  mismatches: 0
rasterizer vs dense sampling of the circle (definition check)
rasterizer special cases
circle fitter
ellipse fitter

63863 checks, 0 failures
```

### Verification Summary

- **Unit tests:** 63,863 checks passed with 0 failures.
- **Problem 1:** Successfully compiled using G++ with MSYS2 UCRT64 and FreeGLUT. The graphical application was launched and tested.
- **Problem 2:** Successfully compiled using G++ with MSYS2 UCRT64 and FreeGLUT. The graphical application was launched and tested.
- **Visual Studio:** Compilation has not been independently verified.
- **Linux/macOS:** Builds have not been independently verified.

---

## Notes

- The project uses C++11-compatible code.
- The graphical applications use FreeGLUT and OpenGL.
- The mathematical components are separated from the graphical interface to make testing and maintenance easier.
- The included Visual Studio solution and project files are retained for Visual Studio users.
- The supplied `glut32.lib` is a 32-bit library. Visual Studio users should ensure that their GLUT library configuration and target architecture are compatible.

---

## Conclusion

This project demonstrates discrete circle rasterization, coordinate mapping, grid-based interaction, numerical linear algebra, and geometric curve fitting.

Both graphical applications were successfully built and executed in the Windows MSYS2 UCRT64 environment, and the automated test suite completed with **63,863 checks and zero failures**.