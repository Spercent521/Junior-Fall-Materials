CXX := xcrun clang++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Wno-deprecated-declarations -O2
CPPFLAGS := -DGL_SILENCE_DEPRECATION
LDLIBS := -framework OpenGL -framework GLUT
TARGET := build/parabola-bresenham
XELATEX := xelatex
REPORT_BUILD := build/report
REPORT_DIR := ../../../docs/report
REPORT_TEX := $(REPORT_DIR)/report.tex
REPORT := $(REPORT_DIR)/report.pdf

.PHONY: all run check check-window report clean
all: $(TARGET)
$(TARGET): main.cpp parabola.hpp Makefile
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@ $(LDLIBS)
run: $(TARGET)
	./$(TARGET)
build/test: test.cpp parabola.hpp Makefile
	mkdir -p build
	$(CXX) $(CXXFLAGS) test.cpp -o $@
check: build/test
	./build/test
check-window: $(TARGET)
	./$(TARGET) --check
	./$(TARGET) --check portrait
report: $(REPORT)
$(REPORT): $(REPORT_TEX) main.cpp parabola.hpp test.cpp Makefile $(REPORT_DIR)/assets/cug-emblem.png $(REPORT_DIR)/assets/parabola-wide.png $(REPORT_DIR)/assets/parabola-narrow.png
	mkdir -p $(REPORT_BUILD)
	cd $(REPORT_DIR) && $(XELATEX) -interaction=nonstopmode -halt-on-error \
		-output-directory=../../src/part4-task/01-parabola-bresenham/$(REPORT_BUILD) report.tex
	cd $(REPORT_DIR) && $(XELATEX) -interaction=nonstopmode -halt-on-error \
		-output-directory=../../src/part4-task/01-parabola-bresenham/$(REPORT_BUILD) report.tex
	cp $(REPORT_BUILD)/report.pdf $(REPORT)
clean:
	rm -rf build
