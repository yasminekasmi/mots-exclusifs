hashtable_dir = ../hashtable/
holdall_dir = ../holdall/
xwc_dir = ../xwc/
CC = gcc
CFLAGS = -std=c2x \
  -Wall -Wconversion -Werror -Wextra -Wpedantic -Wwrite-strings \
  -O2 \
  -I$(hashtable_dir) -I$(holdall_dir) -I$(xwc_dir)  \
  -DHASHTABLE_STATS=0
vpath %.c $(hashtable_dir) $(holdall_dir) $(xwc_dir)
vpath %.h $(hashtable_dir) $(holdall_dir) $(xwc_dir)

objects = xwc.o hashtable.o holdall.o
executable = xwc
makefile_indicator = .\#makefile\#

.PHONY: all clean

all: $(executable)

clean:
	$(RM) $(objects) $(executable)
	@$(RM) $(makefile_indicator)

$(executable): $(objects)
	$(CC) $(objects) -o $(executable)

xwc.o : xwc.c hashtable.h holdall.h
hashtable.o: hashtable.c hashtable.h
holdall.o: holdall.c holdall.h

include $(makefile_indicator)

$(makefile_indicator): makefile
	@touch $@
	@$(RM) $(objects) $(executable)
