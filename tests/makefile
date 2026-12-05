PRO_FILES := $(wildcard unit_tests/*.pro)
EXE_FILES := $(PRO_FILES:.pro=)



all:
	mqt_unit_test -C unit_tests/ run

clean:
	@rm -fv */.qmake.stash
	@rm -fv */*.o
	@rm -fv */Makefile
	@rm -fv $(EXE_FILES)
	@rm -fv buffer/buffer_test
	@rm -fv mix/mix

.PHONY=util_utest
