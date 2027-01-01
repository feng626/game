# Additional instrumented build. The regular application stays optimized.
RUNTIME_FLAGS := -std=c++20 -O1 -gline-tables-only -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -MMD -MP -mmacosx-version-min=13.0
SANOBJ := $(patsubst %.cpp,.work/san/%.o,$(wildcard Game/*.cpp))
CHECKS := TestPlay Expedition Archive Stress Yard Fractures Challenges Season Trail Sightline Finish Century Eaves
SANBINS := $(addprefix .work/san/,$(CHECKS))
.PHONY: check check-runtime
check: check-runtime
	@set -e; for exe in $(SANBINS); do echo "Checking $$exe"; $$exe; done
	SMALL=1 .work/san/Archive
check-runtime: $(SANBINS)
.work/san/%.o: %.cpp
	@mkdir -p $(@D)
	clang++ $(RUNTIME_FLAGS) -c $< -o $@
.work/san/%: .work/san/Tests/%.o $(SANOBJ)
	clang++ $(RUNTIME_FLAGS) $^ -o $@
.SECONDARY:
-include $(wildcard .work/san/*/*.d)
