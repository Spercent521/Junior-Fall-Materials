CXX := xcrun clang++
CPPFLAGS := -DGL_SILENCE_DEPRECATION
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Wno-deprecated-declarations -O2
LDLIBS := -framework OpenGL -framework GLUT
HEADERS := $(wildcard ../../common/*.hpp)
TARGET := build/$(NAME)
.PHONY: all run check check-window clean
all: $(TARGET)
$(TARGET): main.cpp $(HEADERS) Makefile ../../common/program.mk
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@ $(LDLIBS)
run: $(TARGET)
	./$(TARGET)
check:
	$(MAKE) -C ../../verification check GROUP=$(GROUP)
check-window: $(TARGET)
	./$(TARGET) --check
	./$(TARGET) --check --portrait
clean:
	rm -rf build
