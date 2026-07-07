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



/* Switch Fabric table */

extern void    crossbar();
extern void    outputQueued();

struct fabrics {	
	char *name;
	char *descrition;
	void (*func)();
} fabricTable[] = {
    {"crossbar",  "Crossbar switch",    crossbar},
    {"outputQueued",  "Output Queued  switch",    outputQueued},
};

int NUMFABRICS = (sizeof (fabricTable) / sizeof (fabricTable[0]));

#define ALLFABRICS(a,b,c,d) { int ii; \
								 for(ii=0; ii<NUMFABRICS; ii++) \
								 { (fabricTable[ii].func)(a,b,c,d); } }

