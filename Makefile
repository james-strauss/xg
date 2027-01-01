#xg/Makefile

#determine the current architecture
ifndef _ARCH
_ARCH := $(shell uname -s)
endif

#debug
LIBNAME = LIBNAME_not_correctly_set_by_makefile/

#Linux
ifeq ($(_ARCH), Linux)
LIBNAME = libXG.so
endif

#Darwin (MacOSX)
ifeq ($(_ARCH), Darwin)
LIBNAME = libXG.dylib
endif

INSTALL = /usr/bin/install -c

default: install_home docs demos

#makes the libXG.so or libXG.dylib within the src/ dir then copies src/libXG.*, include/xg.h and include/red_black_tree.h to the ~/lib and ~/include directories respectively.
install_home:
	make lib -C src
	[ -d $(HOME)/lib ] || mkdir $(HOME)/lib
	[ -d $(HOME)/include ] || mkdir $(HOME)/include
	$(INSTALL) src/$(LIBNAME) $(HOME)/lib
	$(INSTALL) -m 444 include/xg.h $(HOME)/include
	$(INSTALL) -m 444 include/stack.h $(HOME)/include
	$(INSTALL) -m 444 include/red_black_tree.h $(HOME)/include

#same as above but builds the libXG.so or libXG.dylib with debug flags ON.
debug_home:
	make libdebug -C src
	[ -d $(HOME)/lib ] || mkdir $(HOME)/lib
	[ -d $(HOME)/include ] || mkdir $(HOME)/include
	$(INSTALL) src/$(LIBNAME) $(HOME)/lib
	$(INSTALL) -m 444 include/xg.h $(HOME)/include
	$(INSTALL) -m 444 include/stack.h $(HOME)/include
	$(INSTALL) -m 444 include/red_black_tree.h $(HOME)/include

#same as above but builds the libXG.so or libXG.dylib with profiling flags ON.
prof_home:
	make libprof -C src
	[ -d $(HOME)/lib ] || mkdir $(HOME)/lib
	[ -d $(HOME)/include ] || mkdir $(HOME)/include
	$(INSTALL) src/$(LIBNAME) $(HOME)/lib
	$(INSTALL) -m 444 include/xg.h $(HOME)/include
	$(INSTALL) -m 444 include/stack.h $(HOME)/include
	$(INSTALL) -m 444 include/red_black_tree.h $(HOME)/include

#same as above but builds the libXG.so or libXG.dylib with profiling and debug flags ON.
debugprof_home:
	make libdebugprof -C src
	[ -d $(HOME)/lib ] || mkdir $(HOME)/lib
	[ -d $(HOME)/include ] || mkdir $(HOME)/include
	$(INSTALL) src/$(LIBNAME) $(HOME)/lib
	$(INSTALL) -m 444 include/xg.h $(HOME)/include
	$(INSTALL) -m 444 include/stack.h $(HOME)/include
	$(INSTALL) -m 444 include/red_black_tree.h $(HOME)/include

docs:
	make -C doc

demos:
	make -C demos

clean:
	make clean -C src
	make clean -C demos
	make clean -C doc
