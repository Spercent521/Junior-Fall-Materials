CXX := xcrun clang++
SDK := $(shell xcrun --show-sdk-path)
SOURCE_DIR := ../../../res/OpenGL-sample
BUILD_DIR := build
MIGRATED_DIR := $(BUILD_DIR)/migrated
BINARIES := $(patsubst %.cpp,$(BUILD_DIR)/%,$(notdir $(wildcard $(SOURCE_DIR)/*.cpp)))

CXXFLAGS := -std=c++17 -Wall -Wextra -Wno-deprecated-declarations -Wno-main
CPPFLAGS := -DGL_SILENCE_DEPRECATION -include cstddef
LDLIBS := -framework OpenGL -framework GLUT

.PHONY: all migrate run clean

all: $(BINARIES)

$(MIGRATED_DIR)/%.cpp: $(SOURCE_DIR)/%.cpp
	mkdir -p $(MIGRATED_DIR)
	LC_ALL=C sed \
		-e '/#include[[:space:]]*<windows\.h>/d' \
		-e 's#<gl/glut.h>#<GLUT/glut.h>#g' \
		-e 's#<GL/glut.h>#<GLUT/glut.h>#g' \
		-e 's/void main[[:space:]]*(void)/int main()/g' \
		-e 's/void main[[:space:]]*(int argc, char \*\* argv)/int main(int argc, char **argv)/g' \
		$< > $@

$(BUILD_DIR)/%: $(MIGRATED_DIR)/%.cpp
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -isysroot $(SDK) $< -o $@ $(LDLIBS)

migrate: $(patsubst %.cpp,$(MIGRATED_DIR)/%.cpp,$(notdir $(wildcard $(SOURCE_DIR)/*.cpp)))

# Example: make run-chap2-1
run-%: $(BUILD_DIR)/%
	./$<

clean:
	rm -rf $(BUILD_DIR)
