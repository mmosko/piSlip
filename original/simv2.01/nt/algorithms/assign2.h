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



/*
**++
**  FACILITY:
**
**      Assignment problem solver (2-dimensional, linear sum)
**
**  AUTHORS:
**
**	Copyright (c) 1987, 1992 by
**	Matthew J. Saltzman, Clemson University, Clemson SC
**--
**/

/*
**
**  INCLUDE FILES
**
**/

#include    <limits.h>
#include    <stddef.h>


/*
**
**  MACRO DEFINITIONS
**
**/

#ifndef FALSE
#define	    FALSE	0
#endif
#ifndef TRUE
#define	    TRUE	1
#endif
#ifndef NULL
#define	    NULL	0
#endif
#ifndef CLOCKS_PER_SEC
#define CLOCKS_PER_SEC 1000000
#endif

int **assign2graph();
int **ap2driver();
int assign2();

