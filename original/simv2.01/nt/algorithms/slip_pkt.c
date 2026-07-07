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
	Modified "slip_prime"
	Marc Mosko
	May 4, 1999

	Similar to iSLIP, but will not increment counter when
	input port is packet port.  Keeps servicing same port
	when until "isLast" set in cell header.
*/

#include <string.h>
#include "sim.h"
#include "algorithm.h"
#include "rr.h"
#include "scheduleStats.h"
#include "miscfns.h"


static int selectGrant();
static int selectAccept();
static void createScheduleState();
static InputSchedulerState *createInScheduler();
static OutputSchedulerState *createOutScheduler();


typedef struct {	
  struct Element *next;
  struct Element *prev;
  int *inputAcceptPointer;
  int *outputGrantPointer;
  int *connection;
} State;

void
slip_pkt(action, aSwitch, argc, argv)
	SwitchAction action;
	Switch *aSwitch;
	int argc;
	char **argv;
{
	SchedulerState		*scheduleState=NULL;
	InputSchedulerState	*inputSchedule=NULL;
	OutputSchedulerState	*outputSchedule=NULL;
	int			input, switchOutput, fabricOutput, numFabricOutputs;
	Cell			*aCell=NULL;
	struct List		*fifo=NULL;

	OutputBuffer		*oBuf = NULL;
	int			output;
	int			oldLastPort, oldLastVC;

	if(debug_algorithm)
		printf("Algorithm 'slip_pkt()' called by switch %d\n", aSwitch->switchNumber);
	
	switch(action) {
	case SCHEDULING_USAGE:
		fprintf(stderr, "Options for \"slip_pkt\" scheduling algorithm:\n");
		fprintf(stderr, "    -n number_of_iterations. Default: 1\n");
		break;
	case SCHEDULING_INIT:	
		if(debug_algorithm) printf("	SCHEDULING_INIT\n");
			
		if( aSwitch->scheduler.schedulingState == NULL ) {
			extern int opterr;
			extern int optopt;
			extern int optind;
			extern char *optarg;
			int c;


			/* Allocate scheduler state for this switch */
			createScheduleState(aSwitch);
			scheduleState = (SchedulerState *) aSwitch->scheduler.schedulingState;
			scheduleState->numIterations=1;

			opterr=0;
			optind=1;
			while( (c = getopt(argc, argv, "n:")) != EOF)
				switch (c) {
				case 'n':
					scheduleState->numIterations = atoi(optarg);
					break;
				case '?':
					fprintf(stderr, "-------------------------------\n");
					fprintf(stderr, "slip_pkt: Unrecognized option -%c\n", optopt);
					slip_pkt(SCHEDULING_USAGE,NULL,0,NULL);
					fprintf(stderr, "--------------------------------\n");
					exit(1);
				default:
					break;
				}

				/* Reset and initialize scheduling stats for this switch. */
				scheduleCellStats( SCHEDULE_CELL_STATS_INIT, aSwitch );

				printf("numIterations %d\n", scheduleState->numIterations);
		}

		/* For each packet output port, set to use 3-state output queue */
                for(output=0; output<aSwitch->numOutputs; output++) {
                        aSwitch->outputBuffer[output]->SarState = SAR_Idle;
			if(debug_algorithm)
				printf("SLIP_PKT: Switch %d Output %d Changed to 3-state Output\n",
					aSwitch->switchNumber, output);
		}

		break;

	case SCHEDULING_EXEC:
		{
		int iteration;
		int numConnectionsThisIteration;

		if(debug_algorithm) printf("	SCHEDULING_EXEC\n");

		scheduleState=(SchedulerState *)aSwitch->scheduler.schedulingState;
		numFabricOutputs = aSwitch->numOutputs * 
		aSwitch->fabric.Xbar_numOutputLines;

		/*************** INITIALIZE ***************/
		/* Set up inputs (grants and accepts) */
		for(input=0; input<aSwitch->numInputs; input++) {
			inputSchedule = scheduleState->inputSched[input];
			inputSchedule->accept = NONE;

			for(fabricOutput=0;fabricOutput<numFabricOutputs;fabricOutput++)
				inputSchedule->grant[fabricOutput] = 0;
		}

		/* Set up outputs (accepts) */
		for(fabricOutput=0;fabricOutput<numFabricOutputs;fabricOutput++) {
			outputSchedule = scheduleState->outputSched[fabricOutput];
			outputSchedule->accept=NONE;
			outputSchedule->grant=NONE;
		}


		/* Check for newly arrived cells at head of input queues. */
		for(input=0; input<aSwitch->numInputs; input++)
			for(switchOutput=0; switchOutput<aSwitch->numOutputs; switchOutput++) {
				fifo = aSwitch->inputBuffer[input]->fifo[switchOutput];
				if( fifo->number ) {
					aCell = fifo->head->Object;
					scheduleCellStats(SCHEDULE_CELL_STATS_HEAD_ARRIVAL, aSwitch, aCell);
				}
			}

		/* Calculate and update synchronization stats */
		countSynch(aSwitch);
		/***************  END INITIALIZE ***************/

		/*****************************/
		/*****   Main Loop  **********/
		/*****************************/
		for(iteration=0;iteration<scheduleState->numIterations;iteration++) {
			numConnectionsThisIteration = 0;
			for(fabricOutput=0;fabricOutput<numFabricOutputs;fabricOutput++) {

				/* grant an input for this output line */
				if(debug_algorithm)
					printf("Selecting grant for output %d\n", fabricOutput);
				input = selectGrant(aSwitch, fabricOutput);
				if(debug_algorithm)
					printf("Selected input %d\n", input);

				if( input != NONE ) {
					inputSchedule = scheduleState->inputSched[input];
					outputSchedule=scheduleState->outputSched[fabricOutput];
					inputSchedule->grant[fabricOutput] = 1;
					outputSchedule->grant = input;
				}
			}


			for(input=0; input<aSwitch->numInputs; input++) {
				/* accept output for each input  */
				fabricOutput = selectAccept(aSwitch, input);
				if( fabricOutput >= 0 ) {
					numConnectionsThisIteration++;
					inputSchedule	= scheduleState->inputSched[input];
					outputSchedule	= scheduleState->outputSched[fabricOutput];
					inputSchedule->accept = fabricOutput;
					outputSchedule->accept = input;
					aCell = aSwitch->inputBuffer[input]->fifo[fabricOutput]->head->Object;
					oBuf = aSwitch->outputBuffer[fabricOutput];

					/* SLIP: Accepted, so update grant schedule */
					outputSchedule->last_accepted_grant = input; 
					if( debug_algorithm )
						printf("Output %d (%s) Last Accepted = %d on aCell (%s) isLast %d PID %lu\n",
							fabricOutput,
							oBuf->isPacket ? "PKT" : "CELL",
							input,
							aCell->isPacket ? "PKT" : "CELL",
							aCell->isLast,
							aCell->PID);

					/*	Update the output port state
						We track the port (p) and VC (v) of the last cell
						serviced by the port in any state that goes to CutThrough
						mode (i.e.: 1, 2, 3, 5)
						Idle transitions (E,J,P) reset (p,v).  They are implemented
						in function selectGrant() below.

					In State	Transition			Out State
					---------------------------------------------------------------
					Idle (1)	Any cell not isLast (A)		Cut Through (2)
					Idle (1)	Any cell isLast (L)		CT Last (3)
					CT (2)		cell not (p,v) & !isLast (G)	Queue (4)
					CT (2)		cell not (p,v) & isLast (N)	Queue Last (5)
					CT (2)		cell (p,v) islast (C)		CT Last (3)
					CT (2)		cell (p,v) (B)			CT (2)
					CT (2)		no cell (P)			Idle (1)
					CT Last (3)	cell not (p,v) & !isLast (D)	CT (2)
					CT Last (3)	any cell & isLast (M)		CT Last (3)
					CT Last (3)	cell (p,v) & !isLast (F)	Queue (4)
					CT Last (3)	no cell (E)			Idle (1)
					Queue (4)	islast (p,v) (I)		Queue Last (5)
					Queue (4)	any other (H)			Queue (4)
					Queue Last (5)	Any Cell & !isLast (K)		Cut Through (2)
					Queue Last (5)	Any Cell & isLast (O)		CT Last (3)
					Queue Last (5)	No cell (J)			Idle (1)

					*/

					switch ( oBuf->SarState ) {
					case SAR_QueueOnly:
						break;
					case SAR_Idle:
						/*
							on cold start, (p,v) = (-1, -1), but that will get
							changed after this switch() statement.
						*/
						oBuf->lastPort = input;
						oBuf->lastVC = aCell->VC;

						if( aCell->isLast ) 
							oBuf->SarState = SAR_CTLast;		/* (L) */
						else
							oBuf->SarState = SAR_CutThrough;	/* (A) */
						break;
					case SAR_CutThrough:
						oldLastPort = oBuf->lastPort;
						oldLastVC   = oBuf->lastVC;

						oBuf->lastPort = input;
						oBuf->lastVC = aCell->VC;

						/* if cell not from (p,v), change to Queue mode (G) */
						if( (oldLastPort != input) || (oldLastVC != aCell->VC ) ) {
							if( aCell->isLast )
								oBuf->SarState = SAR_QLast;	/* (N) */
							else
								oBuf->SarState = SAR_QueueMode;	/* (G) */
							break;
						}

						/* Cell from same (p,v).  If islast, do (C) */
						if( aCell->isLast ) {
							oBuf->SarState = SAR_CTLast;
							break;
						}

						/* Cell from (p,v) but not last.  Stay in state (2) via (B) */
						break;

					case SAR_CTLast:
						oldLastPort = oBuf->lastPort;
						oldLastVC   = oBuf->lastVC;

						oBuf->lastPort = input;
						oBuf->lastVC = aCell->VC;

						if( aCell->isLast ) {
							oBuf->SarState = SAR_CTLast;	/* (M) */
							break;
						}
							
						/* if cell from (p,v), change to Queue (F) */
						if( (oldLastPort == input) && (oldLastVC == aCell->VC ) ) {
							oBuf->SarState = SAR_QueueMode;
							break;
						}

						/* Go back to Cut through (D) */
						oBuf->SarState = SAR_CutThrough;
						break;

					case SAR_QueueMode:
						/* don't change the oBuf->lastPort or lastVC */

						if( debug_algorithm ) {
							printf("Output %d in QUEUE mode, waiting for (%d, %d)",
								fabricOutput,
								oBuf->lastPort,
								oBuf->lastVC);
							printf(" and finding (%d, %d) isLast %d\n",
								input,
								aCell->VC,
								aCell->isLast);
						}
								
						/* IsLast from (p,v) go to QueueLast (I) */
						if( (aCell->isLast) && (oBuf->lastPort == input) && (oBuf->lastVC == aCell->VC) ) {
							if( debug_algorithm )
								printf("Output %d changing to QLAST\n", fabricOutput);
							oBuf->SarState = SAR_QLast;
							break;
						}
						/* stay in queue mode (H) */
						break;
					case SAR_QLast:
						/* Any cell, goto Cut through */
						oBuf->lastPort = input;
						oBuf->lastVC = aCell->VC;

						if( aCell->isLast )
							oBuf->SarState = SAR_CTLast; 	/* (O) */
						else
							oBuf->SarState = SAR_CutThrough;/* (K) */

						break;
					} /* switch */

				}
			}

			/* If no connections were made during this iteration, */
			/* the algorithm has converged and so there is no point */
			/* in continuing. */
			if (!numConnectionsThisIteration)
				break;
		}
		scheduleStats(SCHEDULE_STATS_NUM_ITERATIONS, aSwitch, &iteration);

		for(fabricOutput=0; fabricOutput<numFabricOutputs; fabricOutput++) {
			input = scheduleState->outputSched[fabricOutput]->accept;
			aSwitch->fabric.Xbar_matrix[fabricOutput].input = input;
			if(input!=NONE)
				aSwitch->fabric.Xbar_matrix[fabricOutput].cell = (Cell *)
					aSwitch->inputBuffer[input]->fifo[fabricOutput]->head->Object;
		}

		break;
	}

	case SCHEDULING_REPORT_STATS:
		scheduleStats( SCHEDULE_STATS_PRINT_ALL, aSwitch );
		scheduleCellStats( SCHEDULE_CELL_STATS_PRINT_ALL, aSwitch );
		break;
	case SCHEDULING_INIT_STATS:
		scheduleStats( SCHEDULE_STATS_INIT, aSwitch );
		scheduleCellStats( SCHEDULE_CELL_STATS_INIT, aSwitch );
		break;
	case SCHEDULING_REPORT_STATE:
		scheduleState=(SchedulerState *) aSwitch->scheduler.schedulingState;

		numFabricOutputs = aSwitch->numOutputs * 
		aSwitch->fabric.Xbar_numOutputLines;

		printf("Output: ");
		for(fabricOutput=0; fabricOutput<numFabricOutputs; fabricOutput++)
		printf("%2d ", fabricOutput);
		printf("Input: ");
		for(input=0; input<aSwitch->numInputs; input++)
		printf("%2d ", input);
		printf("\n        ");
		for(fabricOutput=0; fabricOutput<numFabricOutputs; fabricOutput++)
		printf("%2d ", 
		     ((scheduleState->outputSched[fabricOutput]->last_accepted_grant) + 1)%aSwitch->numInputs);
		printf("       ");
		for(input=0; input<aSwitch->numInputs; input++)
		printf("%2d ", 
		     ((scheduleState->inputSched[input]->last_accept) 
		      + 1)%numFabricOutputs);
		printf("\n");
		break;
case SCHEDULING_CHECK_STATE_PERIOD:	
    {

#ifdef ERRORS_CHECKED
      /* This portion is not included as it has bugs yet to be
	 corrected */

      /* State is: state of schedulers and connection matrix. */
      /* Search visitedStateList from head to see if already
	 visited this state. 
	 If so, print from that point to end of list. This is one period.  
	 Else, add state to visitedStateList 
	 */
      int period, foundMatch;
      State *aState;
      State *currentState=(State *) malloc(sizeof(State));
      static struct List visitedStateList=NULL;
      struct Element *anElement;
      int **numConnections;
      int totalNumConnections=0;

      if(visitedStateList == NULL)
	visitedStateList = createList();
      numFabricOutputs = aSwitch->numOutputs * 
	aSwitch->fabric.Xbar_numOutputLines;

      currentState->inputAcceptPointer = 
	(int *) malloc(sizeof(int) * aSwitch->numInputs);
      currentState->outputGrantPointer = 
	(int *) malloc(sizeof(int) * numFabricOutputs);
      currentState->connection = 
	(int *) malloc(sizeof(int) * numFabricOutputs);
      scheduleState=(SchedulerState *) aSwitch->scheduler.schedulingState;

      for(input=0; input<aSwitch->numInputs; input++)
	{
	  currentState->inputAcceptPointer[input] = 
	    ((scheduleState->inputSched[input]->last_accept)+1)
	    % numFabricOutputs;
	}
      for(fabricOutput=0; fabricOutput<numFabricOutputs; fabricOutput++)
	{
	  currentState->outputGrantPointer[fabricOutput] = 
	    ((scheduleState->outputSched[fabricOutput]->last_accepted_grant)
	     +1)%aSwitch->numInputs;

	  currentState->connection[fabricOutput] = 
	    aSwitch->fabric.Xbar_matrix[fabricOutput].input;
	}

      aState = (State *) visitedStateList.head;
      foundMatch=0; period=0;
      while( aState )
	{
	  /* Compare */
	  if( foundMatch || ( ( memcmp(aState->inputAcceptPointer, 
				       currentState->inputAcceptPointer,
				       sizeof(int)*aSwitch->numInputs) == 0 ) &&
			      ( memcmp(aState->outputGrantPointer, 
				       currentState->outputGrantPointer,
				       sizeof(int)*numFabricOutputs) == 0 ) &&
			      ( memcmp(aState->connection, 
				       currentState->connection,
				       sizeof(int)*numFabricOutputs) == 0 ) ) )

	    {
	      if( !foundMatch )
		{
		  /* Visited this state before */
		  foundMatch=1;

		  /* Allocate and init space for accumulatng stats */
		  numConnections = (int **) 
		    malloc( sizeof(int *) * aSwitch->numInputs);
		  for(input=0; input<aSwitch->numInputs; input++)
		    numConnections[input] = (int *) 
		      malloc( sizeof(int) * numFabricOutputs);

		  for(input=0; input<aSwitch->numInputs; input++)
		    for(fabricOutput=0; fabricOutput<numFabricOutputs; 
			fabricOutput++)
		      numConnections[input][fabricOutput]=0;

		  printf("\n\nCYCLE RESULTS:\n");
		  printf("------------------\n");
		}

	      period++;
	      printState(aSwitch, aState);
			
	      /* Calculate number of connections for each i-o pair */
	      for(fabricOutput=0; fabricOutput<numFabricOutputs; 
		  fabricOutput++)
		{
		  input = aState->connection[fabricOutput];
		  if( input != NONE )
		    {
		      numConnections[input][fabricOutput]++;
		      totalNumConnections++;
		    }
		}
					
	    }
	  aState = (State *) aState->next;
	}
      if( foundMatch )
	{
	  printf("Cycle length: %d\n", period);
	  printf("Number of connections per cycle: %d\n", totalNumConnections);
	  printf("     ");
	  for(fabricOutput=0; fabricOutput<numFabricOutputs; 
	      fabricOutput++)
	    printf("%2d ", fabricOutput);
	  printf("\n---------------------\n", fabricOutput);
	  for(input=0; input<aSwitch->numInputs; input++)
	    {
	      printf("%2d | ", input);
	      for(fabricOutput=0; fabricOutput<numFabricOutputs; 
		  fabricOutput++)
		printf("%2d ", numConnections[input][fabricOutput]);
	      printf("\n");
	    }
	  printf("\n");
				
	  exit(0);
	}
      else
	{
	  /* Add state to vistedStateList */
	  addElement( &visitedStateList, currentState);
	}
#endif
			
      break;
    }

  default:
    break;
  }

	

	if(debug_algorithm)
		printf("Algorithm 'slip_pkt()' completed for switch %d\n", aSwitch->switchNumber);
}

/***********************************************************************/
static int
selectGrant(Switch *aSwitch, int output) {
	/* Select next requesting input from schedule */

	SchedulerState		*scheduleState = (SchedulerState *)aSwitch->scheduler.schedulingState;
	OutputSchedulerState	*outputSchedule=scheduleState->outputSched[output];
	OutputBuffer		*oBuf = NULL;
	InputBuffer		*inputBuffer;
	Cell			*aCell;

	int			input;
	int			increment;
	int			sched_input;

	int			switchOutput = output/aSwitch->fabric.Xbar_numOutputLines;
	int			start;

	/* Check to see if output has already been accepted by an input from
	an earlier iteration */
	if( outputSchedule->accept != NONE ) {
		if(debug_algorithm)
			printf("Output %d already accepted by input %d\n", output, outputSchedule->accept);
		return(NONE);
	}

	/**************************************/

	/*	We do not worry about state changes here.  We just need to know
		based on our current state if we should set start = 0 or 1.
		That is, "do we advance the grant wheel"?

		Input State	Cell		start
		--------------------------------------
		QueueOnly	Any		1
		Idle		Any		1
		CT		Any		0
		CT Last		Any		1
		Queue		Any		1
		Queue Last	Any		1
	*/

	start = 1;
	if( aSwitch->outputBuffer[output]->SarState == SAR_CutThrough )
		start = 0;

	if(debug_algorithm)
		printf("Output %d selectGrant() with start = %d\n", output, start);


	for(increment=start; increment<=aSwitch->numInputs; increment++) {
		sched_input = (outputSchedule->last_accepted_grant + increment)%(aSwitch->numInputs);
		input = outputSchedule->RR_grants[sched_input];
		inputBuffer = aSwitch->inputBuffer[input];

		if(	( inputBuffer->fifo[switchOutput]->number > 0 ) 
			&& ( scheduleState->inputSched[input]->accept == NONE )) {

			/* STATS */
			/* Mark grantTime for cell at head of line */
			aCell = (Cell *) inputBuffer->fifo[switchOutput]->head->Object;
			scheduleCellStats( SCHEDULE_CELL_STATS_UPDATE_GRANT, aSwitch, aCell);
			/* END STATS */

			/* SLIP: updated only on accept */
			/* outputSchedule->last_accepted_grant = input; */
			if(debug_algorithm)
				printf("Output %d granting to input %d\n", output, input);
			return(input);
		}
	}

	if(debug_algorithm)
		printf("No inputs requested output %d. None granted.\n", output);

	/* set state of output to IDLE if in states CTLast, QLast, or CT (E,J,P) */
	oBuf = aSwitch->outputBuffer[output];
	switch (oBuf->SarState) {
	case SAR_QueueOnly:
		break;
	case SAR_Idle:
		break;
	case SAR_CutThrough:
		oBuf->SarState = SAR_Idle; /* (P) */
		oBuf->lastPort = -1;
		oBuf->lastVC = -1;
		break;
	case SAR_CTLast:
		oBuf->SarState = SAR_Idle; /* (E) */
		oBuf->lastPort = -1;
		oBuf->lastVC = -1;
		break;
	case SAR_QueueMode:
		break;
	case SAR_QLast:
		oBuf->SarState = SAR_Idle; /* (E) */
		oBuf->lastPort = -1;
		oBuf->lastVC = -1;
		break;
	}

	return(NONE);
}

static int
selectAccept(Switch *aSwitch, int input) {
	/* Choose output to accept from schedule */
	SchedulerState		*scheduleState = (SchedulerState *)aSwitch->scheduler.schedulingState;
	InputSchedulerState	*inputSchedule = scheduleState->inputSched[input];

	Cell			*aCell;
	int			output, switchOutput, numFabricOutputs;

	int			increment, sched_output, start, numGrants;

	numFabricOutputs = aSwitch->numOutputs*aSwitch->fabric.Xbar_numOutputLines;

	if( inputSchedule->accept != NONE )
		return( NONE );

	if(debug_algorithm) {
		/*	How many outputs granted to this input? */
		numGrants=0;
		for(output=0; output<numFabricOutputs; output++) {	
			if( inputSchedule->grant[output] == 1 )
				numGrants++;
		}
		printf("Input %d granted by %d outputs\n",input, numGrants);
	}

	/*	If we are in Input Cut-Through mode, start = 0, else start = 1
		Input State	Cell		Transition	start
		QueueOnly	Any		QueueOnly	1
		Idle		Any		Cut-Through	1
		CT		Not IsLast	Cut-through	0
		CT		IsLast		CT 2		0

		CT 2		To same output	Queue Mode	1
		CT 2		To other output	Cut-Through	0
		CT 2		No cell		Idle		1

		Queue		IsLast		Idle		1
		Queue		not IsLast	Queue		1
	*/
	start = 1;
	switch ( aSwitch->inputBuffer[input]->SarState ) {
	case SAR_QueueOnly:
		start = 1;
		break;
	case SAR_Idle:
		start = 1;
		break;
	case SAR_CutThrough:
		start = 0;
		break;
	case SAR_CTLast:
		start = 1;
		break;
	case SAR_QueueMode:
		start = 1;
		break;
	case SAR_QLast:
		/* this case doesn't actually exist -- just avoid complier errors */
		start = 1;
		break;
	}

	if(debug_algorithm)
		printf("Input %d enter in mode %s with state %d\n", input,
			aSwitch->inputBuffer[input]->SarState == SAR_QueueOnly ? "FIFO" : 
			aSwitch->inputBuffer[input]->SarState == SAR_Idle      ? "IDLE" :
			aSwitch->inputBuffer[input]->SarState == SAR_CutThrough? "CUT" :  
			aSwitch->inputBuffer[input]->SarState == SAR_CTLast    ? "CTLAST" :
			aSwitch->inputBuffer[input]->SarState == SAR_QueueMode ? "QUEUE" :
			aSwitch->inputBuffer[input]->SarState == SAR_QLast     ? "QLAST" : "UNK", start);

		
	for( increment=start; increment<=numFabricOutputs; increment++ ) {
		sched_output = (inputSchedule->last_accept + increment) % (numFabricOutputs);
		output = inputSchedule->RR_accepts[sched_output];

		if( inputSchedule->grant[output] == 1 ) {
			switchOutput = output / aSwitch->fabric.Xbar_numOutputLines;
			aCell = (Cell *) aSwitch->inputBuffer[input]->fifo[switchOutput]->head->Object;

			/* Update input buffer state */
			switch ( aSwitch->inputBuffer[input]->SarState ) {
			case SAR_QueueOnly:
				break;
			case SAR_Idle:
				aSwitch->inputBuffer[input]->SarState = SAR_CutThrough;
				break;
			case SAR_CutThrough:
				if( aCell->isLast == 1 )
					aSwitch->inputBuffer[input]->SarState = SAR_CTLast;
				break;
			case SAR_CTLast:
				if( inputSchedule->last_accept == output )
					aSwitch->inputBuffer[input]->SarState = SAR_QueueMode;
				else
					aSwitch->inputBuffer[input]->SarState = SAR_CutThrough;
				break;
			case SAR_QueueMode:
				if( aCell->isLast == 1 )
					aSwitch->inputBuffer[input]->SarState = SAR_Idle;
				break;
			case SAR_QLast:
				break;
			}
			if(debug_algorithm)
				printf("Input %d leave in mode %s\n", input,
					aSwitch->inputBuffer[input]->SarState == SAR_QueueOnly ? "FIFO" : 
					aSwitch->inputBuffer[input]->SarState == SAR_Idle      ? "IDLE" :
					aSwitch->inputBuffer[input]->SarState == SAR_CutThrough? "CUT" :  
					aSwitch->inputBuffer[input]->SarState == SAR_CTLast    ? "CTLAST" :
					aSwitch->inputBuffer[input]->SarState == SAR_QueueMode ? "QUEUE" :
					aSwitch->inputBuffer[input]->SarState == SAR_QLast     ? "QLAST" : "UNK");

			inputSchedule->last_accept = output;

			/* STATS */
			/* Mark cell at head of line as accepted */

			scheduleCellStats( SCHEDULE_CELL_STATS_UPDATE_ACCEPT, aSwitch, aCell);

			if(debug_algorithm)
				printf("Input %d accepting output %d\n", input, output);

			return(output);	
		}
	}

	aSwitch->inputBuffer[input]->SarState = SAR_Idle;
	if(debug_algorithm) {
		printf("Input %d leave in mode IDLE\n", input);
		printf("Input %d not accepting any output\n", input);
	}

	return(NONE);
}


/* Create schedule state variables for aSwitch */
static void
createScheduleState(Switch *aSwitch)
{
	SchedulerState	*scheduleState;
	int		input, output, numFabricOutputs;

	numFabricOutputs = aSwitch->numOutputs*aSwitch->fabric.Xbar_numOutputLines;

	scheduleState = (SchedulerState *) malloc(sizeof(SchedulerState));
	aSwitch->scheduler.schedulingState = scheduleState;

	scheduleState->inputSched = (InputSchedulerState **) malloc( aSwitch->numInputs * sizeof(InputSchedulerState *) );
	for(input=0; input<aSwitch->numInputs; input++)
		scheduleState->inputSched[input] = createInScheduler(aSwitch, input);

	scheduleState->outputSched = (OutputSchedulerState **) malloc( numFabricOutputs * sizeof(OutputSchedulerState *) );
	for(output=0; output<numFabricOutputs; output++)
		scheduleState->outputSched[output]=createOutScheduler(aSwitch, output);
}

static InputSchedulerState *
createInScheduler(Switch *aSwitch, int input)
{	
	SchedulerState 		*scheduleState=aSwitch->scheduler.schedulingState;
	InputSchedulerState	**inputSchedule=scheduleState->inputSched;
	int i, numFabricOutputs;

	numFabricOutputs = aSwitch->numOutputs*aSwitch->fabric.Xbar_numOutputLines;

	inputSchedule[input] = (InputSchedulerState *) malloc( sizeof( InputSchedulerState ) );
	inputSchedule[input]->grant = (int *) malloc( sizeof(int)*numFabricOutputs);
	inputSchedule[input]->RR_accepts = (int *) malloc( sizeof(int)*numFabricOutputs);

	for(i=0; i<numFabricOutputs; i++ )
		inputSchedule[input]->RR_accepts[i] = i;

	inputSchedule[input]->last_accept=0;

	return(inputSchedule[input]);
	
}

static OutputSchedulerState *
createOutScheduler(Switch *aSwitch, int output)
{
	SchedulerState		*scheduleState	= aSwitch->scheduler.schedulingState;
	OutputSchedulerState 	**outputSchedule= scheduleState->outputSched;
	int i;

	outputSchedule[output] = (OutputSchedulerState *) malloc( sizeof( OutputSchedulerState ) );
	outputSchedule[output]->request = (int *) malloc( sizeof(int)*aSwitch->numInputs);
	outputSchedule[output]->RR_grants = (int *) malloc( sizeof(int)*aSwitch->numInputs);

	for(i=0; i<aSwitch->numInputs; i++ )
		outputSchedule[output]->RR_grants[i] = i;
	outputSchedule[output]->last_accepted_grant=0;

	return(outputSchedule[output]);
}

#ifdef USE_ALL_FUNCS

static void
printState(Switch *aSwitch, State *aState)
{
  int input, output, numFabricOutputs;

  numFabricOutputs = aSwitch->numOutputs*aSwitch->fabric.Xbar_numOutputLines;

  printf("Switch %2d:", aSwitch->switchNumber);
  for(output=0; output<numFabricOutputs; output++)
    printf("%3d ", output);
  printf("   Output: ");
  for(output=0; output<numFabricOutputs; output++)
    printf("%2d ", output);
  printf("Input: ");
  for(input=0; input<aSwitch->numInputs; input++)
    printf("%2d ", input);
  printf("\n          ");
  /* Connection matrix */
  for(output=0; output<numFabricOutputs; output++)
    {
      if( aState->connection[output] == NONE )
	printf("  X ");
      else
	printf("%3d ", aState->connection[output] );
    }
  printf("           ");
  /* Output schedulers */
  for(output=0; output<numFabricOutputs; output++)
    printf("%2d ", aState->outputGrantPointer[output]);
  printf("       ");
  /* Input schedulers */
  for(input=0; input<aSwitch->numInputs; input++)
    printf("%2d ", aState->inputAcceptPointer[input]);
  printf("\n");
  printf("-----------------------------------------------------------\n");

}
#endif


