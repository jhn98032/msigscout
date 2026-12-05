
all:
	./build.py --build-all --verbose

install:
	./build.py install

clean:
	./build.py clean
	@$(MAKE) -C tests clean
	@$(MAKE) -C doc clean

distclean:
	@$(MAKE) clean
	chmod a-x src/*.pro src/*.cpp src/*.h

