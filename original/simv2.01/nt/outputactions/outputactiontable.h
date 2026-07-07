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



/* Output Action Table */

/* Output action is responsible for removing cells from an output */
/* queue and moving it to the next switch. */

extern void defaultOutputAction();
extern void strictPriorityOutputAction();
extern void packetOutputAction();
    
struct outputActions {	
	char *name;
	char *descrition;
	void (*func)();
} outputActionTable[] = {
    {"defaultOutputAction", "Default action.", defaultOutputAction},
    {"strictPriorityOutputAction", "Default action with strict priorities", strictPriorityOutputAction},
    {"packetOutputAction", "Default action with packet SAR", packetOutputAction},
};

int NUMOUTPUTACTIONS = (sizeof (outputActionTable) / sizeof(outputActionTable[0]));

#define ALLOUTPUTACTIONS(a,b,c,d) { int ii; \
								 for(ii=0; ii<NUMOUTPUTACTIONS; ii++) \
								 { (outputActionTable[ii].func)(a,b,c,d); } }

