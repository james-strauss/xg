#xg/demos/Makefile

CC = gcc

#enable profiling
PROF = -pg

CFLAGS = -std=c99 -fPIC -fno-common -pedantic -Wall -I../include/ -I$(HOME)/include #`pkg-config --cflags glib-2.0 --libs glib-2.0` -g

#CFLAGS = -ansi -pedantic -Wall -O3 -I$(HOME)/include `pkg-config --cflags glib-2.0 --libs glib-2.0` #$(PROF)

TARGETS = rbtest xglisttest xglodtest xgmodeltest xgmrender xgresults	\
xgtreebuilder xgtreeviewer xgraytrace xgmshadow xgshadowvolume		\
xgdecompose xgheightmap intersecttest intersecttest2 intersecttest3	\
xgmsplat xgraytracefigures intersectspeedtest xgsilhouette		\
xgmultisilhouette xgshadowmap slodsilhouette xgtreestats findteccedges	\
figure3 xgmshowtecc xgtopologytest xgtreebuildersingle xgrefinetest     \
xgpointcollision xgpointproximity xgmultirefine xgslodtest xglodspeed   \
xgrenderspeed xgtreeprint

#determine the current architecture
ifndef _ARCH
_ARCH := $(shell uname -s)
endif

#debug
LDFLAGS = LDFLAGS_not_detected_correctly_by_makefile/

#Linux
ifeq ($(_ARCH), Linux)
LDFLAGS = -L$(HOME)/lib -lGL -lGLU -lglut -lm -lCLUT -lCLIO -lCLU -lCL -lXG -ljpeg -lpng #-lefence
endif

#Darwin (MacOSX)
ifeq ($(_ARCH), Darwin)
LDFLAGS = -L$(HOME)/lib -lCLUT -lCLIO -lCLU -lCL -lXG -framework OpenGL -framework GLUT -framework Cocoa
endif

#LDFLAGS += $(PROF)

default: $(TARGETS)

clean:
	rm -f $(TARGETS) *~ *.o core TAGS

testarch:
	echo $(TARGET_ARCH)
