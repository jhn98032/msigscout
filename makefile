
all:
	./build.py --build-all --verbose

install:
	./build.py install

clean:
	./build.py clean
	@make -C tests

distclean:
	@make clean
	chmod a-x src/*.pro src/*.cpp src/*.h

