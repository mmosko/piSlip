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
	Marc Mosko
	April 25, 1999

	Modified "defaultOutputAction" to support packet reassembly.
	Models packet SAR.
*/

#include "sim.h"
#include "outputAction.h"

extern int burstStats( BurstStatsCommand mode, Switch *aSwitch, 
		       int output,
		       int input );

/* Take next cell from each output buffer and destroy. */
int packetOutputAction(OutputActionCmd cmd, Switch *aSwitch, int argc, char **argv)
{
	Cell		*aCell;
	int		output;
	struct Element	*anElement=NULL;
	struct List	*fromFifo=NULL;
	struct List	*SARlist=NULL;	/* list of all SAR output queues */
	struct List	*VOlist=NULL;	/* virtual output list inside SAR list */
	struct SAR	*SARelem=NULL;
	struct Element	*VOElement=NULL;
	struct Element	*iterElem=NULL;
	int		newVOL = 0;
	char		strName[255];
	OutputBuffer	*oBuf;
	unsigned long	n;
	double		avg, std;
	boolean		bProcess;
	unsigned long long	my_cnt, my_max, my_sum, my_sum2;
	unsigned long long	totalTimes[NUM_SAR];
	int			i;

	switch(cmd) {
	case OUTPUTACTION_USAGE:
		fprintf(stderr, "Options for \"packetOutputAction\" output action:\n");
		fprintf(stderr, "  -m  maxCells per output buffer. Default: Infinite\n");
		fprintf(stderr, "  -n  maxCells per fifo. Default: m/(# inputs)\n");
		fprintf(stderr, "  -o  Measure output queueing departure times. Default: off\n");
		break;
	case OUTPUTACTION_INIT:
		break;
	case OUTPUTACTION_EXEC:
		for(output=0; output<aSwitch->numOutputs; output++) {
			oBuf = aSwitch->outputBuffer[output];
			fromFifo = oBuf->fifo[DEFAULT_PRIORITY];    /* TL */
			SARlist = oBuf->sar;
			newVOL = 0;

			if( oBuf->isPacket ) {
				/*
				fromFIFO is the output of the switch.  We need to feed that in to our
				SAR queues, which reside in the outputBuffer structure
				*/

				/*
					State changed in the slip_pkt.c module.
				*/

				if( debug_output )
					printf("PACKETOUT: Output %d in mode %s ", output, 
						oBuf->SarState == SAR_QueueOnly	? "FIFO" :
						oBuf->SarState == SAR_Idle	? "IDLE" :
						oBuf->SarState == SAR_CutThrough? "CUT" :
						oBuf->SarState == SAR_CTLast    ? "CTLAST" :
						oBuf->SarState == SAR_QueueMode	? "QUEUE" :
						oBuf->SarState == SAR_QLast     ? "QLAST" : "UNK");

				/* track time in SAR state */
				oBuf->timeInSar[oBuf->SarState]++;

				/*
				Step 1: Add any new cell to a virtual FIFO output queue
					The SAR list is a list of "struct SAR", which contains

					struct SAR { 
						unsigned long   PID;            Packet ID for this list
						int             isReady;        if Packet and have last packet
						struct List     *list;
					};


				*/
				
				if( fromFifo->number ) {
					anElement = removeElement(fromFifo);
					aCell = anElement->Object;

					if( debug_output )
						printf("\nPACKETOUT: output %d has FIFO packet PID %lu VC %d From %s isLast %d\n",
							output,
							aCell->PID,
							aCell->VC,
							aCell->cameFromPacket ? "PKT" : "CELL",
							aCell->isLast);

					if( LIST_EMPTY(SARlist) ) {
						/* create a new list */
						newVOL = 1;
						if( debug_output )
							printf("PACKETOUT: SARlist is empty, newVol = %d\n", newVOL);
					}
					else {
						/* iterate through existing lists and try to match */
						/* This is a modified "findObjectInList()" */

						EACH_ELEMENT(SARlist, iterElem) {
							SARelem = (struct SAR *) iterElem->Object;
							if( SARelem->PID == aCell->PID ) {
								VOlist = SARelem->list;
								if( debug_output )
									printf("PACKETOUT: Matched VOL for PID %lu\n",aCell->PID);
								break;
							}
						}

						if( SARelem->PID != aCell->PID ) {
							/* no match, so create new list */
							if( debug_output )
								printf("PACKETOUT: No VOL for PID %lu\n",aCell->PID);
							newVOL = 1;
						}
					} /* list empty */

					if( newVOL ) {
						/* create a new list for cell */
						sprintf(strName,"VOL output %d PID %lu", output, aCell->PID);
						VOlist = createList(strName);
						SARelem = ( struct SAR *) malloc( sizeof(struct SAR));
						SARelem->PID	= aCell->PID;
						SARelem->list	= VOlist;

						iterElem = createElement((void *) SARelem);
						addElement(SARlist, iterElem);

						if( debug_output )
						printf("PACKETOUT: Created VOL for PID %lu\n",aCell->PID);
					}

					/* Okay, SARelem points to a valid SAR queue for the PID and
					   VOlist points to a valid List for the Virtual Output List */

					/* Create an element for "aCell" and add to VOlist */
					VOElement = createElement((void *) aCell);
					addElement(VOlist, VOElement);

					/* Update SAR entry with list status */
					SARelem->isReady= aCell->isLast;

					destroyElement(anElement);

					if( debug_output )
						printf("PACKETOUT: Added PID %lu with isLast = %d\n",aCell->PID, aCell->isLast);
				}

				if( debug_output ) {
					printf("\nPACKETOUT: Dumping SAR list for output %d\n",output);
					printSARList(stdout, SARlist);
				}


				/*
				Step 1a: Compute maximum stats for output buffer
					we track the maximum number of cells and the max #
					of VOLs
				*/
				if( !LIST_EMPTY(SARlist) ) {
					if( SARlist->number > oBuf->pstats.maxVOLcnt )
						oBuf->pstats.maxVOLcnt = SARlist->number;

					n = 0;
					EACH_ELEMENT(SARlist, iterElem) {
						SARelem = (struct SAR *) iterElem->Object;
						n += SARelem->list->number;
					}
					if( n > oBuf->pstats.maxCellcnt )
						oBuf->pstats.maxCellcnt = n;

					oBuf->pstats.cnt++;
					oBuf->pstats.VOLsum  += SARlist->number;
					oBuf->pstats.VOLsum2 += SARlist->number * SARlist->number;
					oBuf->pstats.Cellsum += n;
					oBuf->pstats.Cellsum2+= n * n;
				}

				/*
				Step 2:	Find the first ready VOL.
					NB: We process Packet VOLs in FIFO order.  Find the first VOL
					in the list and remove 1 cell from it.  This makes it easy to
					figure out which VOL we are processing.  Once we start removing
					cells from a VOL, we must flush the entire VOL before we move
					to the next VOL.
				*/
				if( !LIST_EMPTY(SARlist) ) {
					if( debug_output )
						printf("PACKETOUT: SAR list not empty, scanning\n");

					/* In Cut Through mode, begin processing the first VOL
					   immediately if:
						a) isReady is set (same as Queue Mode)
						b) Has at least 2 cells AND current input is PACKET port

					   In queue mode, process the first VOL with isReady set
					*/

					SARelem = NULL;
					bProcess = NO;

					EACH_ELEMENT(SARlist, iterElem) {
						SARelem = (struct SAR *) iterElem->Object;

						/* should really delete these... */
						if( SARelem->list == NULL )
							continue;

						/* Queue mode or Cut through */
						if( LIST_READY(SARelem) ) {
							bProcess = YES;
							if( debug_output )
								printf("PACKETOUT: Found ready SAR list for PID %lu\n",
									SARelem->PID);
							break;
						}

						/* Cut through mode only */
						if( (	(oBuf->SarState == SAR_CutThrough) ||
							(oBuf->SarState == SAR_CTLast) ) &&
							(aCell->cameFromPacket) &&
							LIST_MULTIPLE(SARelem->list) &&
							(SARelem->PID == aCell->PID) ) {

							bProcess = YES;
							if( debug_output )
								printf("PACKETOUT: Found Cut Through SAR list for PID %lu\n",
									SARelem->PID);
							break;
						}
					}

					if( bProcess ) {
						if( debug_output )
							printf("PACKETOUT: Processing cell\n");

						/* The VO list for this flow is ready
						   Remove a cell from it.  If it is the last
						   cell, remove this VOL
						*/

						anElement = removeElement(SARelem->list);
						aCell = anElement->Object;

						/* This switch has finished with this cell.    */
						/* If any, remove the switch dependent header. */
						if( aCell->switchDependentHeader ) {
							free(aCell->switchDependentHeader);
							aCell->switchDependentHeader = NULL;
						}

						/* Update burstiness stats for this output. */
						burstStats(BURST_STATS_UPDATE, aSwitch, output, aCell->commonStats.inputPort);

						/* Update latency statistics for cell and switch. */
						latencyStats(LATENCY_STATS_SWITCH_UPDATE, aSwitch, aCell);
						latencyStats(LATENCY_STATS_CELL_UPDATE, NULL, aCell);

						if( aCell->isPacket )
							latencyStats(LATENCY_STATS_PACKET_UPDATE, NULL, aCell);

						destroyElement(anElement);
						destroyCell(aCell);
						
						/* If VOlist is now empty, remove it */
						if( LIST_EMPTY(SARelem->list) ) {
							if( debug_output )
								printf("PACKETOUT: VOL empty, deleting\n");
							destroyList(SARelem->list);
							SARelem->list = NULL;

							deleteElement(SARlist, iterElem);
							destroyElement(iterElem);
						}
					} /* LIST_READY */
					else {
						/* Update burstiness stats for this output. */
						burstStats(BURST_STATS_UPDATE, aSwitch, output, NONE);
					}
				} /* LIST_EMPTY */

				else {
					/* Update burstiness stats for this output. */
					burstStats(BURST_STATS_UPDATE, aSwitch, output, NONE);

					/* Update output buffer stats */
					oBuf->pstats.cnt++;
				}
			} else { /* oBuf->isPacket */

				/* Cell output port.  This is identical to "defaultOutputAction" */
				if( fromFifo->number ) {
					if( fromFifo->number > 1 ) {
						fprintf(stderr,"output: %d has %d cells queued\n",output,fromFifo->number);
					}

					anElement = removeElement(fromFifo);
					aCell = anElement->Object;


					/* This switch has finished with this cell.    */
					/* If any, remove the switch dependent header. */
					if( aCell->switchDependentHeader ) {
						free(aCell->switchDependentHeader);
						aCell->switchDependentHeader = NULL;
					}

					/* Update burstiness stats for this output. */
					burstStats(BURST_STATS_UPDATE, aSwitch, output, aCell->commonStats.inputPort);

					/* Update latency statistics for cell and switch. */
					latencyStats(LATENCY_STATS_SWITCH_UPDATE, aSwitch, aCell);
					latencyStats(LATENCY_STATS_CELL_UPDATE, NULL, aCell);

					destroyElement(anElement);
					destroyCell(aCell);
				} else {
					/* Update burstiness stats for this output. */
					burstStats(BURST_STATS_UPDATE, aSwitch, 
					output, NONE);
				}
			} /* oBuf->isPacket */
		} /* for output */
		break;


		case OUTPUTACTION_STATS_PRINT:
		printf("\n");
		printf("  Packet Output Port Stats\n");
		printf("  ------------------------\n");
		printf("\n");
		printf("                          Virtual Output Lists\n");
		printf("     Output     Cnt     Max        Sum       Sum^2        Avg        Std     Type\n");
		printf("     ----------------------------------------------------------------------------\n");

		my_cnt = my_max = my_sum = my_sum2 = 0;
		for(output=0; output<aSwitch->numOutputs; output++) {
			oBuf = aSwitch->outputBuffer[output];
			fromFifo = oBuf->fifo[DEFAULT_PRIORITY];    /* TL */
			SARlist = oBuf->sar;

			my_cnt += oBuf->pstats.cnt;
			if( oBuf->pstats.maxVOLcnt > my_max ) my_max = oBuf->pstats.maxVOLcnt;
			my_sum += oBuf->pstats.VOLsum;
			my_sum2+= oBuf->pstats.VOLsum2;
			if( oBuf->pstats.cnt ) {	
				avg = (double) oBuf->pstats.VOLsum / oBuf->pstats.cnt;
				std = sqrt((double) oBuf->pstats.VOLsum2 / oBuf->pstats.cnt - avg*avg);
			}
			else {
				avg = 0.0;
				std = 0.0;
			}
 	
			printf("     %5d   %6qu   %5qu   %8qu  %10qu   %8.3f   %8.3f     %s\n",
				output,
				oBuf->pstats.cnt,
				oBuf->pstats.maxVOLcnt,
				oBuf->pstats.VOLsum,
				oBuf->pstats.VOLsum2,
				avg, std,
				oBuf->isPacket ? "PKT":"CELL");
		}
		if( my_cnt ) {	
			avg = (double) my_sum / my_cnt;
			std = sqrt((double) my_sum2 / my_cnt - avg*avg);
		}
		else {
			avg = 0.0;
			std = 0.0;
		}
		printf("   %5s   %6qu   %5qu   %8qu  %10qu   %8.3f   %8.3f\n",
			"VOL all",
			my_cnt,
			my_max,
			my_sum,
			my_sum2,
			avg, std);
		printf("\n");
		printf("                                 Cell\n");
		printf("     Output     Cnt     Max        Sum       Sum^2        Avg        Std     Type\n");
		printf("     ----------------------------------------------------------------------------\n");

		my_cnt = my_max = my_sum = my_sum2 = 0;
		for(output=0; output<aSwitch->numOutputs; output++) {
			oBuf = aSwitch->outputBuffer[output];
			fromFifo = oBuf->fifo[DEFAULT_PRIORITY];    /* TL */
			SARlist = oBuf->sar;
			
			my_cnt += oBuf->pstats.cnt;
			if( oBuf->pstats.maxCellcnt > my_max ) my_max = oBuf->pstats.maxCellcnt;
			my_sum += oBuf->pstats.Cellsum;
			my_sum2+= oBuf->pstats.Cellsum2;
			if( oBuf->pstats.cnt ) {	
				avg = (double) oBuf->pstats.Cellsum / oBuf->pstats.cnt;
				std = sqrt((double) oBuf->pstats.Cellsum2 / (double) oBuf->pstats.cnt - avg*avg);
			}
			else {
				avg = 0.0;
				std = 0.0;
			}
 	
			printf("     %5d   %6qu   %5qu   %8qu  %10qu   %8.3f   %8.3f     %s\n",
				output,
				oBuf->pstats.cnt,
				oBuf->pstats.maxCellcnt,
				oBuf->pstats.Cellsum,
				oBuf->pstats.Cellsum2,
				avg, std,
				oBuf->isPacket ? "PKT":"CELL");
		}
		if( my_cnt ) {	
			avg = (double) my_sum / my_cnt;
			std = sqrt((double) my_sum2 / my_cnt - avg*avg);
		}
		else {
			avg = 0.0;
			std = 0.0;
		}
		printf("  %5s   %6qu   %5qu   %8qu  %10qu   %8.3f   %8.3f\n",
			"Cell all",
			my_cnt,
			my_max,
			my_sum,
			my_sum2,
			avg, std);

		for( i = 0; i < NUM_SAR; i++)
			totalTimes[i] = 0;

		/*               1         2         3         4         5         6 */
		/*      12345678901234567890123456789012345678901234567890123456789012345678901234567890 */
		printf("\n                          TIME IN SAR STATE\n");
		printf("    Output        QO      Idle        CT       CTL         Q        QL     Total\n");
		printf("    ----------------------------------------------------------------------------\n");
		for(output=0; output<aSwitch->numOutputs; output++) {
			oBuf = aSwitch->outputBuffer[output];
			for( i = 0; i < NUM_SAR; i++ )
				totalTimes[i] += oBuf->timeInSar[i];

			printf("     %5d  %8qu  %8qu  %8qu  %8qu  %8qu  %8qu  %8qu\n",
				output,
				oBuf->timeInSar[SAR_QueueOnly],
				oBuf->timeInSar[SAR_Idle],
				oBuf->timeInSar[SAR_CutThrough],
				oBuf->timeInSar[SAR_CTLast],
				oBuf->timeInSar[SAR_QueueMode],
				oBuf->timeInSar[SAR_QLast],

				oBuf->timeInSar[SAR_QueueOnly] +
				oBuf->timeInSar[SAR_Idle] +
				oBuf->timeInSar[SAR_CutThrough] +
				oBuf->timeInSar[SAR_CTLast] +
				oBuf->timeInSar[SAR_QueueMode] +
				oBuf->timeInSar[SAR_QLast]
				);
		}
		printf(" %9s  %8qu  %8qu  %8qu  %8qu  %8qu  %8qu  %8qu\n",
			"Total SAR",
			totalTimes[SAR_QueueOnly],
			totalTimes[SAR_Idle],
			totalTimes[SAR_CutThrough],
			totalTimes[SAR_CTLast],
			totalTimes[SAR_QueueMode],
			totalTimes[SAR_QLast],
			totalTimes[SAR_QueueOnly] +
			totalTimes[SAR_Idle] +
			totalTimes[SAR_CutThrough] +
			totalTimes[SAR_CTLast] +
			totalTimes[SAR_QueueMode] +
			totalTimes[SAR_QLast]
			);
		
		break;
	default:
		fprintf(stderr, "Illegal OutputAction cmd: %d\n", cmd);
		exit(1);
		break;
	} /* switch */
	return (0);
}

