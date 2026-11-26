CXX := xcrun clang++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Wno-deprecated-declarations -O2
CPPFLAGS := -DGL_SILENCE_DEPRECATION
LDLIBS := -framework OpenGL -framework GLUT
TARGET := build/active-edge-table-polygon
.PHONY: all run clean
all: $(TARGET)
$(TARGET): main.cpp
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@ $(LDLIBS)
run: $(TARGET)
	./$(TARGET)
clean:
	rm -rf build
