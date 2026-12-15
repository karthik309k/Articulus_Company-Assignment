# Builds and runs the unit tests of the platform independent core with g++ (Linux/macOS/MinGW).
# The GLUT front ends are built with Visual Studio (see ../README.md).
CORE = ../Common
SOURCES = tests.cpp $(CORE)/LinearAlgebra.cpp $(CORE)/PointGrid.cpp $(CORE)/GridMapper.cpp \
          $(CORE)/PointNormalizer.cpp $(CORE)/CircleRasterizer.cpp $(CORE)/CircleFitter.cpp \
          $(CORE)/EllipseFitter.cpp

tests: $(SOURCES) $(wildcard $(CORE)/*.h)
	$(CXX) -std=c++11 -O2 -Wall -Wextra -pedantic -I$(CORE) $(SOURCES) -o tests

test: tests
	./tests

clean:
	rm -f tests
.PHONY: test clean
