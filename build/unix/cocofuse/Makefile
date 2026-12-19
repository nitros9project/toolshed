include ../rules.mak

BINARY = cocofuse

vpath %.c ../../../$(BINARY)

OS := $(shell uname)
ifeq ($(OS),Darwin)
CFLAGS	+= -I../../../include -Wall -DDEBUG
CFLAGS  += -F/Library/Frameworks
LDFLAGS	+= -L/usr/local/lib -L../libtoolshed -L../libcoco -L../libdragondos -L../libflex -L../libdiskimage -L../libnative -L../libcecb -L../libdecb -L../libmisc -L../librbf -L../libsys -ltoolshed -lcoco -ldragondos -lflex -ldiskimage -lnative -lcecb -ldecb -lrbf -lmisc -lsys -lm
# libfuse-t's install name is @rpath/libfuse-t.dylib
LDFLAGS += -lfuse-t -Wl,-rpath,/usr/local/lib
else
CFLAGS	+= -I../../../include -Wall -DDEBUG
LDFLAGS	+= -L/usr/local/lib -L../libtoolshed -L../libcoco -L../libdragondos -L../libflex -L../libdiskimage -L../libnative -L../libcecb -L../libdecb -L../libmisc -L../librbf -L../libsys -ltoolshed -lcoco -ldragondos -lflex -ldiskimage -lnative -lcecb -ldecb -lrbf -lmisc -lsys -lm -lfuse
endif

$(BINARY):	$(BINARY).o
	-$(CC) -o $@ $^ $(LDFLAGS)

clean:
	$(RM) *.o $(BINARY)
