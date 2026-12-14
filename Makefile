CXX ?= c++
CPPFLAGS += -Isrc $(shell pkg-config --cflags sdl2 libwebp)
CXXFLAGS ?= -O2 -g0
CXXFLAGS += -std=c++17 -fno-math-errno -Wall -Wextra -Wpedantic -Wshadow
LDLIBS += $(shell pkg-config --libs sdl2 libwebp) -lGL -pthread
BIN ?= Dustline
OBJDIR ?= build
SOURCES := $(wildcard src/*.cpp)
OBJ := $(patsubst src/%.cpp,$(OBJDIR)/%.o,$(SOURCES)) $(OBJDIR)/assets.o
.PHONY: all clean run test fonts
all: $(BIN)
$(BIN): $(OBJ)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@
$(OBJDIR)/%.o: src/%.cpp | $(OBJDIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
$(OBJDIR):
	mkdir -p $@
$(OBJDIR)/assets.o: src/assets.S assets/outpost.webp assets/type.bin assets/OpenSans-OFL.txt assets/Liberation-LICENSE.txt | $(OBJDIR)
	$(CC) -c $< -o $@
# The atlas ships prebuilt. Only its regeneration requires FreeType and the source fonts.
fonts: | $(OBJDIR)
	$(CXX) -O2 -std=c++17 tools/type.cpp -o $(OBJDIR)/type $$(pkg-config --cflags --libs freetype2 libwebp)
	$(OBJDIR)/type
run: $(BIN)
	./$(BIN)
test: $(BIN)
	./$(BIN) --test
clean:
	rm -rf $(OBJDIR) $(BIN)
-include $(OBJ:.o=.d)

CORE := $(filter-out $(OBJDIR)/main.o $(OBJDIR)/tests.o,$(OBJ))
CHECKS := $(OBJDIR)/playthrough $(OBJDIR)/matches
ARCHIVE := Dustline-Linux-$(shell uname -m).tar.gz

.PHONY: check install uninstall package
check: test $(CHECKS)
	./$(OBJDIR)/playthrough
	./$(OBJDIR)/matches
$(CHECKS) $(OBJDIR)/benchmark: $(OBJDIR)/%: tests/%.cpp $(CORE)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@
install: Dustline
	./launcher.sh
uninstall:
	./launcher.sh --remove
package: Dustline
	tar --owner=0 --group=0 --numeric-owner --transform='s|^|Dustline/|' -czf $(ARCHIVE) Dustline icon.svg launcher.sh README.md \
	    Makefile .clang-format .gitignore assets src tests tools screenshots/*.webp

build/showcase: tools/showcase.cpp $(CORE)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@
.PHONY: movie
movie: build/showcase
	mkdir -p screenshots
	./build/showcase
	ffmpeg -hide_banner -loglevel error -y -i build/film.mp4 -f f32le -ar 48000 -ac 2 -i build/film.f32 -c:v copy -c:a aac -b:a 160k -movflags +faststart screenshots/Dustline.mp4
