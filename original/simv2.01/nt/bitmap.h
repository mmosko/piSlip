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



#ifndef _BITMAP_H
#define _BITMAP_H

/* #define BITMAP_BYTES 20 */

#define BITMAP_BYTES 128  /* v2.01 value changed to 128 */

typedef struct
{
  unsigned char byte[BITMAP_BYTES];
}Bitmap;

extern void bitmapReset(Bitmap *bitmap);
extern void bitmapSetBit(int bit, Bitmap *bitmap);
extern void bitmapResetBit(int bit, Bitmap *bitmap);
extern int bitmapIsBitSet(int bit, Bitmap *bitmap);
extern int bitmapAnyBitSet(Bitmap *bitmap);
extern int bitmapNumSet(Bitmap *bitmap);
extern void bitmapPrint(FILE *fp, Bitmap *bitmap, int length);

#endif

