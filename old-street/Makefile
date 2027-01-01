CXX = clang++
CXXFLAGS = -std=c++20 -Wall -Wextra -Wno-unused-parameter -O3 -fno-math-errno -ffp-contract=fast -MMD -MP -mmacosx-version-min=13.0
LDFLAGS = -framework GameController -framework AppKit -framework Metal -framework MetalKit -framework Foundation -framework ImageIO -framework CoreGraphics -framework QuartzCore -framework AVFoundation -framework AudioToolbox -framework CoreAudio -framework UniformTypeIdentifiers
SOURCES = $(wildcard Game/*.cpp)
GAME = $(patsubst %.cpp,.work/%.o,$(SOURCES))
PLAYER = $(patsubst %.mm,.work/%.o,$(wildcard MacPlayer/*.mm))
REPLAY = .work/MacPlayer/Renderer.o .work/Tests/Render.o .work/Tests/Main.o .work/MacPlayer/Overlay.o
.PHONY: all player test pictures stress labels shaders
all: player test
player: .work/OldStreet
pictures: .work/replay
.work/OldStreet: $(GAME) $(PLAYER)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS) -o $@
.PHONY: crevices artcheck
artcheck: .work/artcheck
	./.work/artcheck
.work/artcheck: $(GAME) .work/Tests/Art.o
	$(CXX) $(CXXFLAGS) $^ -o $@
crevices: .work/crevices
	.work/crevices .work/Crevices.r8
	mv .work/Crevices.r8 Assets/Crevices.r8
.work/crevices: $(GAME) .work/Tools/Crevices.o
	$(CXX) $(CXXFLAGS) $^ -o $@
.work/replay: $(GAME) $(REPLAY)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS) -o $@
.work/simulation: $(GAME) .work/Tests/TestPlay.o
	$(CXX) $(CXXFLAGS) $^ -o $@
stress: $(GAME) .work/Tests/Stress.o
	$(CXX) $(CXXFLAGS) $^ -o .work/stress
	./.work/stress
shaders:
	@mkdir -p .work
	$(CXX) -std=c++20 -O2 -fobjc-arc Tools/compile.mm -framework Foundation -framework Metal -o .work/compile
	.work/compile .work/Street.metallib
	cp -X .work/Street.metallib Assets/Street.metallib
labels:
	@mkdir -p .work
	$(CXX) -std=c++20 -O2 -fobjc-arc Tools/labels.mm -framework Foundation -framework CoreGraphics -framework CoreText -o .work/labels
	.work/labels
test: .work/simulation
	./.work/simulation
.PHONY: finish
finish: .work/finish
	./.work/finish
.work/finish: $(GAME) .work/Tests/Finish.o
	$(CXX) $(CXXFLAGS) $^ -o $@
.PHONY: century
century: .work/century
	./.work/century
.work/century: $(GAME) .work/Tests/Century.o
	$(CXX) $(CXXFLAGS) $^ -o $@
.work/%.o: %.mm
	@mkdir -p $(@D)
	$(CXX) -fobjc-arc $(CXXFLAGS) -c $< -o $@
.work/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@
-include $(wildcard .work/*/*.d)


.PHONY: tour
tour: $(GAME) .work/Tests/LongRun.o
	$(CXX) $(CXXFLAGS) $^ -o .work/tour
	./.work/tour
.PHONY: archive
archive: $(GAME) .work/Tests/Archive.o
	$(CXX) $(CXXFLAGS) $^ -o .work/archive
	./.work/archive
.PHONY: checkpoint listen
checkpoint: $(GAME) .work/Tests/Slot.o
	$(CXX) $(CXXFLAGS) $^ -framework Foundation -o .work/slot
	./.work/slot
listen: $(GAME) .work/Tests/Audio.o
	$(CXX) $(CXXFLAGS) $^ -o .work/mix
	./.work/mix
.PHONY: expedition
expedition: $(GAME) .work/Tests/Expedition.o
	$(CXX) $(CXXFLAGS) $^ -o .work/expedition
	./.work/expedition
.PHONY: courtyard
courtyard: $(GAME) .work/Tests/Yard.o
	$(CXX) $(CXXFLAGS) $^ -o .work/courtyard
	./.work/courtyard
.PHONY: fractures
fractures: $(GAME) .work/Tests/Fractures.o
	$(CXX) $(CXXFLAGS) $^ -o .work/fractures
	./.work/fractures
.PHONY: starts challenges
starts: .work/starts
	@mkdir -p Assets/Starts
	./.work/starts
.work/starts: $(GAME) .work/Tests/Starts.o
	$(CXX) $(CXXFLAGS) $^ -o $@
challenges: .work/challenges starts
	./.work/challenges
.work/challenges: $(GAME) .work/Tests/Challenges.o
	$(CXX) $(CXXFLAGS) $^ -o $@

# Asset production without any gameplay, automated playthrough or capture.
.PHONY: assemble-shader catalog-art
assemble-shader:
	@mkdir -p .work
	$(CXX) -std=c++20 -O2 -fobjc-arc Tools/compile.mm -framework Foundation -framework Metal -o .work/assemble-shader
	.work/assemble-shader .work/Season.metallib --assemble
	cp -X .work/Season.metallib Assets/Street.metallib
catalog-art: .work/catalog-art
.work/catalog-art: $(GAME) .work/MacPlayer/Renderer.o .work/Tools/Album.o
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS) -o $@

.PHONY: season
season: .work/season
	./.work/season
.work/season: $(GAME) .work/Tests/Season.o
	$(CXX) $(CXXFLAGS) $^ -o $@

.PHONY: trail
trail: .work/trail
	./.work/trail
.work/trail: $(GAME) .work/Tests/Trail.o
	$(CXX) $(CXXFLAGS) $^ -o $@

.PHONY: sightline
sightline: .work/sightline
	./.work/sightline
.work/sightline: $(GAME) .work/Tests/Sightline.o
	$(CXX) $(CXXFLAGS) $^ -o $@

.PHONY: eaves
eaves: .work/eaves
	./.work/eaves
.work/eaves: $(GAME) .work/Tests/Eaves.o
	$(CXX) $(CXXFLAGS) $^ -o $@
