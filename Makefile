CC ?= cc
CFLAGS = -O3 -std=c99 -Wall -Wextra
LDFLAGS = -lm

BINS = build/synth_ep build/synth_sideb build/synth_citypop build/synth_cello build/synth_vol2

.PHONY: all render clean

all: $(BINS)

build/%: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) $< $(LDFLAGS) -o $@

render: all
	@mkdir -p out
	@cd out && ../build/synth_ep && ../build/synth_sideb && ../build/synth_citypop && ../build/synth_cello && ../build/synth_vol2
	@echo "Rendered all 16 stereo 44.1 kHz WAV tracks into ./out/!"

clean:
	rm -rf build out
