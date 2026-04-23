.PHONY: all
TARGETS= norM norM-hl multiM multiM-hl dualM dualM-hl predM predM-hl

all: $(TARGETS)

norM: pmsort-script.c
	gcc -O2 $< -D NorM -o $@

norM-hl: pmsort-script.c
	gcc -O2 $< -D NorM -D HIGH_LAT -o $@



multiM: pmsort-script.c
	gcc -O2 $< -D MultiM -o $@

multiM-hl: pmsort-script.c
	gcc -O2 $< -D MultiM -D HIGH_LAT -o $@


dualM: pmsort-script.c
	gcc -O2 $< -D DualM -o $@

dualM-hl: pmsort-script.c
	gcc -O2 $< -D DualM -D HIGH_LAT -o $@

predM: pmsort-script.c
	gcc -O2 $< -D PredM -o $@

predM-hl: pmsort-script.c
	gcc -O2 $< -D PredM -D HIGH_LAT -o $@

clean:
	rm $(TARGETS)


