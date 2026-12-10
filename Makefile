# Builds both programs: hooks/build/hooks_checker and record_polynomial/build/record_polynomial_checker.
# Each directory also builds on its own (make -C hooks, make -C record_polynomial).
.PHONY: all hooks record_polynomial test clean

all: hooks record_polynomial

hooks record_polynomial:
	$(MAKE) -C $@

test:
	$(MAKE) -C hooks test
	$(MAKE) -C record_polynomial test

clean:
	$(MAKE) -C hooks clean
	$(MAKE) -C record_polynomial clean
