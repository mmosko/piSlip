/* ****************************************************************
 * Copyright Stanford University 1998,99 - All Rights Reserved
 ****************************************************************** 

 * Permission to use, copy, modify, and distribute this software 
 * and its documentation for any purpose is hereby granted without 
 * fee, provided that the above copyright notice appears in all copies
 * and that both the copyright notice, this permission notice, and 
 * the following disclaimer appear in supporting documentation, and 
 * that the name of Stanford University, not be used in advertising or 
 * publicity pertaining to distribution of the software without specific,
 * written prior permission.
 * 
 * STANFORD UNIVERSITY, DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS
 * SOFTWARE, INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND 
 * FITNESS. IN NO EVENT SHALL STANFORD UNIVERSITY BE LIABLE FOR ANY 
 * SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER 
 * RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION 
 * OF CONTRACT, NEGLIGENCE OR OTHER ACTION, ARISING OUT OF OR IN 
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */


#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <math.h>
#include "bitmap.h"
#include "stat.h"
#include "histogram.h"
#include "lists.h"
#include "switchStats.h"
#include "types.h"
#include "latencyStats.h" 


#define debug_sim 0
#define debug_memory 0
#define debug_cell 0

#define safe_sqrt(x)  (((x) < 0)? (0): sqrt((x)))

extern Switch	    *createSwitch();
extern InputBuffer  *createInputBuffer();
extern OutputBuffer *createOutputBuffer();

extern Cell     *createCell();
extern void     destroyCell();
extern Cell    *createMulticastCell();
extern Cell    *copyCell();
extern double   erand48();
extern double   drand48();
extern long   lrand48();
extern long   nrand48();
extern long   mrand48();
extern long   jrand48();
extern void   srand48();

/* Marc Mosko -- global packet ID for packet traffic */
extern unsigned long	PID_last;

extern Switch **switches;
extern int numSwitches;
extern long simulationLength;

