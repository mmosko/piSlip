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



/* Switch Algorithm table */

extern void     nullSchedulingAlgorithm();
extern void     fifo();
extern void     pim();
extern void     slip_prime();
extern void     slip_pkt();
extern void     maxsize();
extern void     mcast_random();
extern void     pri_fifo();   
extern void     pri_mcast_random();
extern void     pri_slip_prime();   
extern void     pri_combo();   

struct algorithms {	
	char *name;
	char *descrition;
	void (*func)();
} algorithmTable[] = {
	{"null",		"Null algorithm. Does nothing",    nullSchedulingAlgorithm}, 
	{"fifo",		"Random FIFO. Single FIFO per input",    fifo},
	{"pim",			"DEC SRC Parallel Iterative Matching",   pim},
	{"slip_prime",		"Slip to avoid starvation", slip_prime},
	{"maxsize",		"Maximum, using Matthew J. Saltzman's code", maxsize},
	{"mcast_random",	"Multicast: random assignment", mcast_random},
	{"pri_fifo",		"Fifo with \"strict\" priorities", pri_fifo},
	{"pri_mcast_random",	"Multicast: random assignment with strict priorities", pri_mcast_random},
	{"pri_slip_prime",	"slip_prime with \"strict\" priorities", pri_slip_prime},
	{"pri_combo",		"pri_fifo with pri_mcast_random", pri_combo},
	{"slip_pkt",		"Slip_prime for Packet data ", slip_pkt},
};

int NUMALGORITHMS = (sizeof (algorithmTable) / sizeof (algorithmTable[0]));

#define ALLALGORITHMS(a,b,c,d) { int ii; \
								 for(ii=0; ii<NUMALGORITHMS; ii++) \
								 { (algorithmTable[ii].func)(a,b,c,d); } }

