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



/* Input Action Table */

/* Input actions are responsible for accepting a cell at a switch */
/* input port, adding/initializing any switch-dependent state/stats */
/* and placing the cell in the correct input buffer. */

/* extern void     defaultInputAction(); */

extern void  defaultInputAction(); 

struct inputActions {	
	char *name;
	char *descrition;
	void (*func)();
} inputActionTable[] = {
    {"defaultInputAction", "Default action. No VCI translation.", defaultInputAction},
};

int NUMINPUTACTIONS = (sizeof (inputActionTable) / sizeof(inputActionTable[0]));

#define ALLINPUTACTIONS(a,b,c,d,e,f,g,h) { int ii; \
								 for(ii=0; ii<NUMINPUTACTIONS; ii++) \
								 { (inputActionTable[ii].func)(a,b,c,d,e,f,g,h); } }
