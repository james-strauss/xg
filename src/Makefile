#xg/src/Makefile
CC = gcc
DEBUGFLAGS = -ggdb -DDEBUG -O0
PROFFLAGS = -pg
CFLAGS = -std=c99 -fPIC -fno-common -pedantic -Wall -I../include/ -I$(HOME)/include #`pkg-config --cflags glib-2.0`

#determine the current architecture
ifndef _ARCH
_ARCH := $(shell uname -s)
endif

#debug
DYNAMIC_OPTION = DYNAMIC_OPTION_not_correctly_set_by_makefile/
LIBNAME = LIBNAME_not_correctly_set_by_makefile/
APPLEEXTRAS = APPLEEXTRAS_not_correctly_set_by_makefile/

#Linux
ifeq ($(_ARCH), Linux)
DYNAMIC_OPTION = -shared
LIBNAME = libXG.so
APPLEEXTRAS = 
endif

#Darwin (MacOSX)
ifeq ($(_ARCH), Darwin)
DYNAMIC_OPTION = -dynamiclib -framework OpenGL -framework GLUT
LIBNAME = libXG.dylib
APPLEEXTRAS = -L$(HOME)/lib -lCL -lCLU -lCLIO
endif

DEPS = red_black_tree.o stack.o xg.o xghalf_edge.o			\
       xginstrumentation.o xglist.o xglist_link.o xglod.o		\
       xgmerge_tree.o xgmerge_tree_build.o xgmodel.o			\
       xgnode.o xgparams.o xgtopology.o xgtopology_build.o		\
       xgsplit_collapse.o						\
       xgview.o xgview_cone.o xgview_plane.o xgview_silhouette.o	\
       xgview_sphere.o xgview_lod.o xgview_projection.o xgsilhouette.o  \
       xgshadow_volume.o xgedgecostmetrics.o

default: lib

lib: $(DEPS)
	$(CC) $(DYNAMIC_OPTION) $(APPLEEXTRAS) -o $(LIBNAME) $(DEPS) 

libdebug: CFLAGS += $(DEBUGFLAGS)
libdebug: $(DEPS)
	$(CC) $(DYNAMIC_OPTION) $(APPLEEXTRAS) -o $(LIBNAME) $(DEPS)

libprof: CFLAGS += $(PROFFLAGS)
libprof: $(DEPS)
	$(CC) $(DYNAMIC_OPTION) $(APPLEEXTRAS) -o $(LIBNAME) $(DEPS)

libdebugprof: CFLAGS += $(DEBUGFLAGS) $(PROFFLAGS)
libdebugprof: $(DEPS)
	$(CC) $(DYNAMIC_OPTION) $(APPLEEXTRAS) -o $(LIBNAME) $(DEPS)

clean:
	rm -f *~ $(DEPS) $(LIBNAME)
