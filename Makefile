CC ?= cc
CFLAGS = -O3 -std=c99 -Wall -Wextra
LDFLAGS = -lm

BINS = build/synth_ep build/synth_sideb build/synth_citypop build/synth_cello \
       build/synth_vol2 build/synth_vol3 \
       build/opna_synth build/shrine_bell build/okayama_dawn build/bossa_coffee

.PHONY: all render clean

all: $(BINS)

build/%: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) $< $(LDFLAGS) -o $@

render: all
	@mkdir -p out
	@cd out && ../build/synth_ep && ../build/synth_sideb && ../build/synth_citypop && ../build/synth_cello \
	  && ../build/synth_vol2 && ../build/synth_vol3 \
	  && ../build/opna_synth && ../build/shrine_bell && ../build/okayama_dawn && ../build/bossa_coffee
	@echo "Rendered all 31 stereo 44.1 kHz WAV tracks into ./out/!"

clean:
	rm -rf build out
