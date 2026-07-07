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



#include "sim.h"
/***********************************************************/
/************ Some useful debug functions ******************/
/***********************************************************/

/* For crossbar switches, print the connection matrix. */
void printMatrix( aSwitch )
  Switch *aSwitch;
{
  int output, numFabricOutputs;

  numFabricOutputs=aSwitch->numOutputs*aSwitch->fabric.Xbar_numOutputLines;

  printf("Switch %d:  ", aSwitch->switchNumber);
  for(output=0; output<aSwitch->numOutputs; output++)
    printf("%3d ", output);
  printf("\n           ");
  for(output=0; output<numFabricOutputs; output++)
    {
      if( aSwitch->fabric.Xbar_matrix[output].input == NONE )
	printf("  X ");
      else
	printf("%3d ", aSwitch->fabric.Xbar_matrix[output].input );
    }
  printf("\n");
}

/* Print the level of input fifos. */
void printInputFifoLevels( Switch *aSwitch )
{
	int	input;
	int	output;
	int	priority;
	int	out;
	int	i;
	int	max;
	Cell		*aCell=NULL;
	struct List	*aList=NULL;

	for( input=0; input<aSwitch->numInputs; input++ ) {
		max = 0;
		for(priority=0; priority<aSwitch->numPriorities; priority++) {
			printf("Input %3d priority %3d: ", input, priority);
			out = priority;
			for(output=0; output<aSwitch->numOutputs; output++) {
				if( aSwitch->inputBuffer[input]->fifo[out]->number > max )
					max = aSwitch->inputBuffer[input]->fifo[out]->number;
				printf("%3d ", aSwitch->inputBuffer[input]->fifo[out]->number);
				out += aSwitch->numPriorities;
			}
			printf("%3d ", aSwitch->inputBuffer[input]->mcastFifo[priority]->number);
			printf("\n");
			
			/* print the top 3 PIDs */
			for (i = 0; i < max; i++ ) {
				printf("%22d: ", i);
				out = priority;
				for(output=0; output<aSwitch->numOutputs; output++) {
					if( i < aSwitch->inputBuffer[input]->fifo[out]->number ) {
						aList = aSwitch->inputBuffer[input]->fifo[out];
						aCell = GetElement( aList, i);
						if( aCell != NULL ) 
							printf("%3lu%s", aCell->PID,
								aCell->isLast ? "*":" ");
						else 
							printf("%3d ", -2);
					}
					else
						printf("___ ");
					out += aSwitch->numPriorities;
				}
				printf("\n");
			}
			
	      }
	}
}
