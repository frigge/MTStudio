all: debug

release:
	cd build_release; rm -rf shaders/*; make -j24; cd ..

debug:
	cd build; rm -rf shaders/*; make -j24; cd ..
