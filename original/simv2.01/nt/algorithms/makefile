ACC=
CC=$(ACC) gcc
REMCFLAGS	      =  -Wall -Wshadow -I.. -DLIST_HISTOGRAM -DLIST_STATS

DEST	      = .

HDRS	      = algorithm.h\
		algorithmTable.h\
		assign2.h\
		miscfns.h\
		pim.h\
		rr.h\
		scheduleStats.h\

INSTALL	      = /etc/install

LD	      = ld

LDFLAGS	      =

LIBS	      = 

OBJS	      = ${SRCS:.c=.o}

PRINT	      = pr

PROGRAM       = algorithms.o

SHELL	      = /bin/sh

SRCS	      = ap2driver.c \
		assign2sap.c \
		fifo.c \
		maxsize.c \
		mcast_random.c \
		miscfns.c\
		nullSchedulingAlgorithm.c \
		pim.c \
		pri_fifo.c \
		pri_mcast_random.c \
		pri_slip_prime.c\
		pri_combo.c\
		scheduleStats.c \
		slip_prime.c  \
		slip_pkt.c 


SYSHDRS	      =
all:	
		$(MAKE) optall

optall: 
		$(MAKE) $(PROGRAM) CFLAGS="-O3 $(REMCFLAGS)"

debugall:
		$(MAKE) $(PROGRAM) CFLAGS="-g $(REMCFLAGS)"

$(PROGRAM)::     $(OBJS) $(LIBS)
		@echo "Linking clean sim: $(PROGRAM) ..."
		$(LD) -r $(OBJS) $(LDFLAGS) $(LIBS) -o $(PROGRAM)
		@echo "done"

clean:;		rm -f $(OBJS) $(PROGRAM) core

clobber:;	rm -f $(OBJS) $(PROGRAM) core tags

depend:;	makedepend -o.o -- $(REMCFLAGS) -- $(SRCS)

echo:;		@echo $(HDRS) $(SRCS)

index:;		ctags -wx $(HDRS) $(SRCS)

install::	$(PROGRAM)
		@echo Installing $(PROGRAM) in $(DEST)
#		@-strip $(PROGRAM)
		@if [ $(DEST) != . ]; then \
		(rm -f $(DEST)/$(PROGRAM); $(INSTALL) -f $(DEST) $(PROGRAM)); fi

print:;		@$(PRINT) $(HDRS) $(SRCS)

tags:           $(HDRS) $(SRCS); @ctags $(HDRS) $(SRCS)

update:		$(DEST)/$(PROGRAM)

# DO NOT DELETE THIS LINE -- make depend depends on it.

