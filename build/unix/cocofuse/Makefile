include ../rules.mak

BINARY = cocofuse

vpath %.c ../../../$(BINARY)

# Relink when a library changes
LIBDEPS = ../libtoolshed/libtoolshed.a ../libcoco/libcoco.a ../libdragondos/libdragondos.a ../libflex/libflex.a \
	../libdiskimage/libdiskimage.a ../libnative/libnative.a ../libcecb/libcecb.a ../libdecb/libdecb.a \
	../librbf/librbf.a ../libmisc/libmisc.a ../libsys/libsys.a

LIBS = $(patsubst %,-L%,$(dir $(LIBDEPS))) $(patsubst ../lib%,-l%,$(patsubst %/,%,$(dir $(LIBDEPS)))) -lm

OS := $(shell uname)
ifeq ($(OS),Darwin)
CFLAGS	+= -I../../../include -Wall -DDEBUG -MMD -MP
CFLAGS  += -F/Library/Frameworks
LDFLAGS	+= -L/usr/local/lib $(LIBS)
# libfuse-t's install name is @rpath/libfuse-t.dylib
LDFLAGS += -lfuse-t -Wl,-rpath,/usr/local/lib
else
CFLAGS	+= -I../../../include -Wall -DDEBUG -MMD -MP
LDFLAGS	+= -L/usr/local/lib $(LIBS) -lfuse
endif

$(BINARY):	$(BINARY).o $(LIBDEPS)
	-$(CC) -o $@ $(BINARY).o $(LDFLAGS)

clean:
	$(RM) *.o *.d $(BINARY)

-include $(BINARY).d
