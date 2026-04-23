.PHONY: all
TARGETS= listrank naiverank

all: $(TARGETS)

listrank: list_rank_with_script.c
	gcc -O2 $< -D bundledLR -o $@

naiverank: list_rank_with_script.c
	gcc -O2 $< -D naiveLR -D HIGH_LAT -o $@


clean:
	rm $(TARGETS)


