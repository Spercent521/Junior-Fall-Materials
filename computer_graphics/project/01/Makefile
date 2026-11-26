CXX := xcrun clang++
CPPFLAGS := -DGL_SILENCE_DEPRECATION
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Wno-deprecated-declarations -O0 -g
LDLIBS := -framework OpenGL -framework GLUT
TARGET := build/environment_check

.PHONY: all run check

all: $(TARGET)

$(TARGET): src/environment_check.cpp Makefile
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@ $(LDLIBS)

run: $(TARGET)
	./$(TARGET)

check: $(TARGET)
	./$(TARGET) --check
