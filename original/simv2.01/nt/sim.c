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

//#include <sys/time.h>
#include <math.h>
#include <malloc.h>
#include <string.h>
#include <time.h>
#include "sim.h"
#include "algorithm.h"
#include "algorithmTable.h"
#include "fabric.h"
#include "fabricTable.h"
#include "traffic.h"
#include "trafficTable.h"
#include "inputAction.h"
#include "inputActionTable.h"
#include "outputAction.h"
#include "outputActionTable.h"

#define DEFAULT_SIMULATION_LENGTH 100
#define STOP_THRESHOLD 0.0001 
#define NUM_TIMES_MUST_MEET_STOP_CONDITION 10
#define CHECK_STOP (simulationLength/50+1)

#define CHECK_MEMORY_USAGE (simulationLength/50+1)
#define MAX_ALLOWED_MEMORY_USAGE 20000000

#define INPUT_FIFO_NUM_BINS		 20
#define INPUT_FIFO_MIN_BIN		 (double) 2.0
#define INPUT_FIFO_BIN_STEPSIZE	 (double) 2.0

#define OUTPUT_FIFO_NUM_BINS	 20
#define OUTPUT_FIFO_MIN_BIN		 (double) 2.0
#define OUTPUT_FIFO_BIN_STEPSIZE (double) 2.0

#define TOPLEVEL_OPTION_DELIMITERS "IOAFT"

/*** static char ident[] = "@(#)ATM Switch Simulator Revision 1.5"; ***/

/**********************static functions **************/
static int  skip();
static time_t timeDiff();
static void getFunctionSpecificOptions();
static void parseRestOfLine();
static int parseTuples();
static void configSimulationFile();
static void configSimulationSimple();
static void headerInformation();
static int memoryUsage();
static int checkStopCondition();

/******functions defined here and also used elsewhere***********/

void FatalError();

/******functions defined elsewhere and used here***********/
extern void switchStats();/* from switchStats.c */
extern void burstStats(); /* from switchStats.c */
extern void printInputFifoLevels(); /* from debug.c */
extern void printMatrix();/* from debug.c */
extern int getAllocAmount();/* from circBuffer.c */
extern void gethostname(); /* some platforms e.g. SunOS complain if this is not
			      declared */


/*****************************************************/
/********** Universal time measured in cells. ********/
/*****************************************************/
long now=0;
long resetStatsTime=NONE;
unsigned long globalSeed=0;


Switch **switches;
int numSwitches=1;
long simulationLength=DEFAULT_SIMULATION_LENGTH; 

/* Marc Mosko -- global packet ID */
unsigned long PID_last = 0;

/**************************************************/
/*************main function ***********************/
/**************************************************/
int main(argc, argv)
  int argc;
char **argv;
{
  Switch *aSwitch;
  int switchNumber;
  int input,output;

  char c;
  int i;
  extern char *optarg;
  extern int optind;
  extern int opterr;

  /* User values */
  int numInp = 8;
  int numOutCell = 8;
  int numOutPkt  = 0;

  /* Levels of priority */
  int priorityLevel = 1; 

  int simStopped=CONTINUE_SIMULATION;
  int fflag=0;
  int pflag=0;
  int checkPeriod=0;

  /* XXX Temp for varying internal speeds */
  int trafficPeriod=1;
  int fabricPeriod=1;
  int outputPeriod=1;

  char configFilename[MAXSTRING];
  char switchAlgorithm[MAXSTRING];
  char switchFabric[MAXSTRING];
  char trafficModel[MAXSTRING];
  char inputAction[MAXSTRING];
  char outputAction[MAXSTRING];

  /************************************************************/
  /* For long simulation runs: check that simulation does not */
  /* use too much memory.                                     */
  /************************************************************/
  int memUsed=0, memMaxUsed=0;

  /************************************************************/
  /******* Used to measure how long the simulation runs *******/
  /************************************************************/
  time_t startTime, stopTime;

  /*****************************************************************/
  /* Default switch scheduling algorithm, fabric and traffic model */
  /*****************************************************************/
  switchAlgorithm[0] = '\0';
  strcpy(trafficModel, trafficModelTable[0].name);
  strcpy(inputAction,  inputActionTable[0].name);
  strcpy(outputAction, outputActionTable[0].name);
  strcpy(switchFabric, fabricTable[0].name);

  /*********************************************************/
  /*********** Print header information to stdout **********/
  /*********************************************************/
  headerInformation(argc,argv);

  /*********************************************************/
  /*********** Note time that simulation starts ************/
  /*********************************************************/
  time(&startTime);
  /* srand48(startTime); */

  /*********************************************************/
  /************** Parse top level user options *************/
  /*********************************************************/
  opterr=0;
  optind=1;
  for(i=0; i<=argc; i++)
    {
      c = getopt(argc, argv, "a:b:hcf:i:r:u:n:l:pt:s:e:q:O:I:A:T:F:"); 
      switch (c)
	{
	case 'a':	/* Number of Cell outputs */
	  numOutCell = atoi(optarg);
	  break;
	case 'b':	/* Number of packet outputs: default=8 */
	  numOutPkt =  atoi(optarg);
	  break;
	case 'n':	/* Number of switches: default=1 */
	  numSwitches = atoi(optarg);
	  break;
	case 'c':	/* Check for cycles in state: default NO */
	  checkPeriod = 1;
	  break;
	case 'i':	/* Number of inputs: default=8 */
	  numInp =  atoi(optarg);
	  break;
	case 'l':	/* Length of simulation in cells: default=100 */
	  simulationLength =  atoi(optarg);
	  break;
	case 'r':	/* Reset Stats time */
	  resetStatsTime = atol(optarg);
	  break;
	case 't':	/* Traffic Period */
	  trafficPeriod = atoi(optarg);
	  printf("Traffic period: %d\n", trafficPeriod);
	  break;
	case 's':	/* Switch/Scheduling/Fabric Period */
	  fabricPeriod = atoi(optarg);
	  printf("Fabric period: %d\n", fabricPeriod);
	  break;
	case 'e':	/* Output/Exit Period */
	  outputPeriod = atoi(optarg);
	  printf("Output period: %d\n", outputPeriod);
	  break;
	case 'f':	/* Set up filename */
	  fflag = 1;
	  strcpy(configFilename, optarg);
	  break;
	case 'p':	/* Inidicate progress as simulation proceeds */
	  pflag = 1;
	  break;
	case 'q':       /* Define how many levels of priority */
	  priorityLevel = atoi(optarg);
	  printf("Levels of priority: %0d\n", priorityLevel);
	  break;
	case 'u':       /* Sets random seed for rand generators */
	  globalSeed = atoi(optarg);
      if(globalSeed == 0)
      {
	    time((time_t *) &globalSeed);
	    printf("Randomly selected seed: ");
      }
	  printf("Simulation using seed %lu\n",globalSeed);
	  break;
	case 'I':	/* Input Action */
	  strcpy(inputAction,optarg);
	  optind=skip("IOAFT", optind, argc, argv);
	  break;
	case 'O':	/* Output Action */
	  strcpy(outputAction,optarg);
	  optind=skip("IOAFT", optind, argc, argv);
	  break;
	case 'T':	/* Traffic algorithm */
	  strcpy(trafficModel, optarg);
	  optind=skip("IOAFT", optind, argc, argv);
	  break;
	case 'F':	/* Switch Fabric */
	  strcpy(switchFabric, optarg);
	  optind=skip("IOAFT", optind, argc, argv);
	  break;
	case 'A':	/* Switch scheduling algorithm */
	  strcpy(switchAlgorithm, optarg);
	  optind=skip("IOAFT", optind, argc, argv);
	  break;
	case 'h':
	  fprintf(stderr, "usage: %s \n", argv[0]);
	  fprintf(stderr, "GENERAL options:\n");
	  fprintf(stderr, "    -a Num Cell Output.  Default: 8\n");
	  fprintf(stderr, "    -b Num Packet Output.  Default: 0\n");
	  fprintf(stderr, "    -h This help message \n");
	  fprintf(stderr, "    -n numswitches. Default: 1\n");
	  fprintf(stderr, "    -i numInputs.   Default: 8\n");
	  fprintf(stderr, "    -l simulationlength. Default: 100\n");
	  fprintf(stderr, "    -r resetStatsTime. Default: simLength/10\n");
	  fprintf(stderr, "    -c Check for cycles in state while scheduling. No options required \n");
	  fprintf(stderr, "    -t Traffic Period Default: 1 \n");
	  fprintf(stderr, "    -s Fabric Period Default: 1 \n");
	  fprintf(stderr, "    -e Exit or Output Period Default: 1 \n");
	  fprintf(stderr, "    -p Indicate progress\n");
	  fprintf(stderr, "    -f configFilename.Default: none\n");
	  fprintf(stderr, "    -q priorityLevels. Default: 1\n");  
	  fprintf(stderr, "    -u globalSeed. Default: None \n");  
	  fprintf(stderr, "\nTraffic Models:\n");
	  fprintf(stderr, "    -T trafficModel.  Default: %s\n", 
		 trafficModelTable[0].name);
	  fprintf(stderr, "----------------------------------------\n");
	  ALLTRAFFICMODELS(TRAFFIC_USAGE, NULL, NULL, NULL, NULL);
	  fprintf(stderr, "\nInput Actions:\n");
	  fprintf(stderr, "    -I inputAction. Default: %s\n", 
		 inputActionTable[0].name);
	  fprintf(stderr, "----------------------------------------\n");
	  ALLINPUTACTIONS(INPUTACTION_USAGE, NULL, NULL, NULL, NULL, NULL, NULL,NULL);
	  fprintf(stderr, "\nSwitch scheduling algorithms:\n");
	  fprintf(stderr, "    -A switchAlgorithm.  Default: none\n");
	  fprintf(stderr, "----------------------------------------\n");
	  ALLALGORITHMS(SCHEDULING_USAGE, NULL, NULL, NULL);
	  fprintf(stderr, "\nOutput Actions:\n");
	  fprintf(stderr, "    -O outputAction.Default: %s\n", 
		 outputActionTable[0].name);
	  fprintf(stderr, "----------------------------------------\n");
	  ALLOUTPUTACTIONS(OUTPUTACTION_USAGE, NULL, NULL, NULL);
	  fprintf(stderr, "\nSwitch Fabrics:\n");
	  fprintf(stderr, "    -F switchFabric.Default: %s\n",fabricTable[0].name);
	  fprintf(stderr, "----------------------------------------\n");
	  ALLFABRICS(FABRIC_USAGE, NULL, NULL, NULL);
	    
	  exit(0);
	default:
	  break;
	}
				
    }


  /************************************************************/
  /***** Create switches and initialize simulation ************/
  /************************************************************/
  if( !fflag )
    configSimulationSimple( argc, argv, 
			    numSwitches, numInp, numOutCell, numOutPkt, priorityLevel,
			    simulationLength, 
			    switchFabric, switchAlgorithm, trafficModel,
			    inputAction, outputAction);
  else
    configSimulationFile( configFilename, &numSwitches );

  if( resetStatsTime == NONE )
    resetStatsTime = simulationLength / 2;
  printf("ResetStatsTime %ld\n", resetStatsTime);


	/* enable stats */
	for( switchNumber = 0; switchNumber < numSwitches; switchNumber++ ) {
		aSwitch = switches[switchNumber];
		for(input=0; input< aSwitch->numInputs; input++) 
			for(output=0; output<aSwitch->numOutputs; output++)
				/*enableListStats( aSwitch->inputBuffer[input]->fifo[output], LIST_STATS_LATENCY); */
				enableListStats( aSwitch->inputBuffer[input]->fifo[output], LIST_STATS_TA_OCCUPANCY);
	}


  /**************************************************************/
  /******************* START SIMULATION *************************/
  /**************************************************************/
  for( now=0; (now<simulationLength) && (simStopped==CONTINUE_SIMULATION); 
       now++ )
    {
      if(debug_sim)
	{
	  printf("\nTIME %ld\n", now);
	  printf("---------\n");
	}


      /* Is it time to reset statistics? */
      if( now == resetStatsTime || now == 0 ) {
	for( switchNumber=0; switchNumber<numSwitches; switchNumber++) {
		aSwitch = switches[switchNumber];
		printf("Resetting stats for switch: %d at time %lu\n", switchNumber, now);
		switchStats(SWITCH_STATS_RESET, aSwitch); 
		latencyStats(LATENCY_STATS_SWITCH_INIT, aSwitch, NULL);
		for(output=0; output<aSwitch->numOutputs; output++) {
			burstStats(BURST_STATS_RESET, aSwitch, output); 
			aSwitch->outputBuffer[output]->pstats.maxVOLcnt	= 0;
			aSwitch->outputBuffer[output]->pstats.maxCellcnt = 0;
			aSwitch->outputBuffer[output]->pstats.cnt	= 0;
			aSwitch->outputBuffer[output]->pstats.VOLsum	= 0;
			aSwitch->outputBuffer[output]->pstats.VOLsum2	= 0;
			aSwitch->outputBuffer[output]->pstats.Cellsum	= 0;
			aSwitch->outputBuffer[output]->pstats.Cellsum2	= 0;

			for (i = 0; i < NUM_SAR; i++ )
				aSwitch->outputBuffer[output]->timeInSar[i]	= 0;

		}
		(aSwitch->scheduler.schedulingAlgorithm)(SCHEDULING_INIT_STATS, aSwitch, aSwitch, NULL);
		(aSwitch->fabric.fabricAction)(FABRIC_STATS_INIT, aSwitch);
	}
	} /* if */


      /******************************************************/
      /********* Determine new traffic **********************/
      /************** for every switch **********************/
      /******************************************************/
      for( switchNumber=0; switchNumber<numSwitches; switchNumber++)
	{
	  if(now%trafficPeriod) continue;

	  if(debug_sim)
	    {
	      printf("SWITCH %d:\n", switchNumber);
	      printf("---------\n");
	    }
	  aSwitch = switches[switchNumber];

	  /***********************************************************/
	  /* The following is temporary until separate traffic units */
	  /* are implemented: */
	  /***********************************************************/
	  /* Determine new traffic for each input of switch */
	  if(debug_sim) printf("	New traffic\n");

	  for( input=0; input<aSwitch->numInputs; input++ )
	    {
	      if( (aSwitch->inputBuffer[input]->trafficModel)
		  (TRAFFIC_GENERATE, aSwitch, input, NULL, NULL) == 
		  STOP_SIMULATION)
		simStopped = STOP_SIMULATION;
	    }
	  if(debug_sim) printf("	Finished New traffic\n");

	}



      /**********************************************************/
      /******** Execute fabric action for all switches **********/
      /** Fabric transfers cells from input to output queues ****/
      /**********************************************************/
      for( switchNumber=0; switchNumber<numSwitches; switchNumber++)
	{

	  if(now%fabricPeriod) continue;
	
	  aSwitch = switches[switchNumber];	

	  for( input=0; input<aSwitch->numInputs; input++ )
		(aSwitch->inputAction)(INPUTACTION_CELL_CREDIT_ARRIVAL_CHECK, aSwitch, input, NULL);

	  /***************************************************/
	  /********  Execute Scheduling Algorithm ************/
	  /***************************************************/

	  if(debug_sim)	
	    {
	      printf("Levels BEFORE scheduling\n");
	      printInputFifoLevels( aSwitch );
	    }

	  if(debug_sim) printf("	Execute Scheduling Algorithm\n");
	  /* Configure switch: returns configuration matrix */
	  (aSwitch->scheduler.schedulingAlgorithm)(SCHEDULING_EXEC, aSwitch);

	  if(debug_sim)	
	    {
	      printf("Matrix AFTER scheduling\n");
	      printMatrix( aSwitch );
	    }

	  if(debug_sim)
	    (aSwitch->scheduler.schedulingAlgorithm)
	      (SCHEDULING_REPORT_STATE,aSwitch);

	  if( checkPeriod )
	    (aSwitch->scheduler.schedulingAlgorithm)
	      (SCHEDULING_CHECK_STATE_PERIOD, aSwitch); 

	  if(debug_sim) printf("	Switch fabric execution\n");
	  /* Transfer cells into/out of switch fabric. */
	  (aSwitch->fabric.fabricAction)(FABRIC_EXEC, aSwitch, NULL, NULL);
	}


      /**********************************************************/
      /******** Execute output actions for all switches *********/
      /**********************************************************/
      for( switchNumber=0; switchNumber<numSwitches; switchNumber++)
	{
	  if(now%outputPeriod) continue;

	  aSwitch = switches[switchNumber];	

	  if(debug_sim) printf("	Switch output execution\n");
	  /* Transfer cells to next switch or destroy. */
	  (aSwitch->outputAction)(OUTPUTACTION_EXEC, aSwitch);
	}

      /**********************************************************/
      /******* Per celltime statistics for each switch. *********/
      /**********************************************************/
      for( switchNumber=0; switchNumber<numSwitches; switchNumber++)
	{
	  aSwitch = switches[switchNumber];	
	  switchStats( SWITCH_STATS_PER_CELL_UPDATE, aSwitch );  

	  /* update input action */
	  for(input=0; input<aSwitch->numInputs; input++)
	    (aSwitch->inputAction)(INPUTACTION_PER_CELL_UPDATE, aSwitch, 
				   input, NULL);
	}

      /**********************************************************/
      /*********** See if end condition has been met ************/
      /********  Currently based on mean cell latency ***********/
      /**********************************************************/
      if( now%CHECK_STOP == 0 )
	{
	  if( checkStopCondition() ) 
	    simStopped = STOP_SIMULATION;
	  if( pflag )	
	    fprintf(stderr, "now=%ld, %lu ", 
		    now, simulationLength);
	}

      /**********************************************************/
      /*********** See if memory usage is too high **************/
      /**********************************************************/
      if( now%CHECK_MEMORY_USAGE == 0 )
	{
	  memUsed = memoryUsage();
	  if( memUsed > memMaxUsed )
	    memMaxUsed = memUsed;
	  if( memUsed > MAX_ALLOWED_MEMORY_USAGE )
	    {
	      simStopped = STOP_SIMULATION;
	      printf("sim: too much memory allocated: %d bytes\n", memUsed);
	    }
	}
		
    }

  /***********************************************************/
  /**************** SIMULATION HAS COMPLETED *****************/
  /***********************************************************/
  printf("\n\n\n");
  printf("===============================================================\n");
  printf("======================== RESULTS ==============================\n");
  printf("===============================================================\n");
  printf("Simulation stopped at time: %lu\n", now);
  printf("Maximum memory used: %d bytes\n", memMaxUsed);
  time(&stopTime);
  printf("# Simulation runtime: %lu secs\n\n", timeDiff(stopTime, startTime));

  for( switchNumber=0; switchNumber<numSwitches; switchNumber++)
    {
      printf("====================================================\n");
      printf("====================== SWITCH %4d =================\n", 
	     switchNumber);
      printf("====================================================\n");
      aSwitch = switches[switchNumber];
      /* Information about traffic */
      printf("  Traffic Information\n");
      printf("  -------------------\n");
      printf("  I/P  model  Util\n");
      for(input=0; input<aSwitch->numInputs; input++)
	{
	  (aSwitch->inputBuffer[input]->trafficModel)
	    (REPORT_TRAFFIC_STATS, aSwitch, input);
	}
      
      printf("\n");
      /* Print stats from input action(s). */
      (aSwitch->inputAction)(INPUTACTION_STATS_PRINT, aSwitch, NULL, NULL);

      switchStats(SWITCH_STATS_PRINT_ALL, aSwitch ); 
      (aSwitch->scheduler.schedulingAlgorithm)
	(SCHEDULING_REPORT_STATS, aSwitch);

      latencyStats(LATENCY_STATS_SWITCH_PRINT, aSwitch, NULL);
      (aSwitch->fabric.fabricAction)(FABRIC_STATS_PRINT, aSwitch);

      printf("\n");
      printf("  OUTPUT BURSTINESS\n");
      printf("  -----------------\n");
      printf("   O/P  Avg   SD   \n");
      printf("  -----------------\n");
      for( output=0; output<aSwitch->numOutputs;output++)
		burstStats(BURST_STATS_PRINT, aSwitch, output);
     
      (aSwitch->outputAction)(OUTPUTACTION_STATS_PRINT, aSwitch, NULL, NULL);
    }

  latencyStats(LATENCY_STATS_CELL_PRINT, NULL, NULL);

	free(switches); /* Added Sundar */
  exit(0);
}


/**********************************************************************/
/********************* Support Routines *******************************/
/**********************************************************************/
static int checkStopCondition()
{
  /* 
     Currently: 
     if mean delay of cells changes 
     less than STOP_THRESHOLD in a CHECK_STOP period, 
     then return STOP_SIMULATION;
     else return CONTINUE_SIMULATION;
	*/

  static double lastValue=0.0;
  static int numTimesMetStopCondition=0;
  double thisValue;
  double diff;

  thisValue = latencyStats(LATENCY_STATS_RETURN_AVG, NULL, NULL);
  if( thisValue == 0 )
    return(NO);
  diff = fabs((lastValue - thisValue) / thisValue );
  if( diff < STOP_THRESHOLD )
    numTimesMetStopCondition++;
  else
    numTimesMetStopCondition = 0;
  if( numTimesMetStopCondition >= NUM_TIMES_MUST_MEET_STOP_CONDITION )
    {
      printf("Stopped because converged at time: %ld\n", now);
      return(STOP_SIMULATION);
    }
  else
    {
      lastValue = thisValue;
      return(NO);
    }
		
}

/*************************************************************/
static int memoryUsage()
{
  return(getAllocAmount());
}

/**************************************************************/
static void headerInformation(argc, argv)
  int argc;
char **argv;
{
  int i;
  char hostname[MAXSTRING];
  time_t aTime;

  printf("##################################################\n");
  for(i=0;i<argc;i++)
    printf("%s ", argv[i]); 
  time(&aTime);
  printf("\n# Date %s", ctime(&aTime)); 

  gethostname(hostname, MAXSTRING);
  printf("# Machine %s\n", hostname);
  printf("##################################################\n");
}

/***************************************************************/
void FatalError(aString)
  char *aString;
{
  fprintf(stderr, "sim: Fatal Error at time %ld.\n", now);
  fprintf(stderr, "sim: %s.\n", aString);
  exit(1);
}


/* 
	Create switches and assign switch algorithms and their parameters,
	and traffic models and their parameters.
   	All switches have same number of inputs and outputs.
   	All switches have same switch algorithms.
   	All inputs have same traffic model.
*/

static void configSimulationSimple( argc, argv, dnumSwitches, numInp, numOutCell, numOutPkt,
					priorityLevel, thissimulationLength, 
					switchFabric, switchAlgorithm, trafficModel,
					inputAction, outputAction)
	int  argc;
	char **argv;
	int dnumSwitches, numInp, numOutCell, numOutPkt;
	int priorityLevel;       
	int thissimulationLength; /* Changing the name of the variable
										so that it does not clash with the global variable */
	char *switchFabric, *switchAlgorithm, *trafficModel;
	char *inputAction, *outputAction;
{
  Switch *aSwitch;

  int switchNumber;
  int input;	

  int numInputs[128], numOutputs[128];
  int found, i;

  int numArgs;
  char **argVector;
  /* Allocate space for argVector pointers */
  argVector = (char **) malloc( MAXSTRING * sizeof(char *) );
  for(i=0; i<MAXSTRING; i++)
    argVector[i] = (char *) malloc( MAXSTRING * sizeof(char) );

  for( switchNumber=0; switchNumber<dnumSwitches; switchNumber++ )
    {
      numInputs[switchNumber] = numInp;
      numOutputs[switchNumber] = numOutCell + numOutPkt;
    }
	

  printf("PARAMETERS\n");
  printf("----------\n");
  printf("Numswitches     %d\n", dnumSwitches);
  printf("Simlength      %d\n", thissimulationLength);

  /* Create switches */
  switches = (Switch **) malloc( dnumSwitches*sizeof( Switch * ) );
  for( switchNumber=0; switchNumber<dnumSwitches; switchNumber++)
    {
      printf("Switch %d \n", switchNumber);
      printf("    Numinputs       %d\n", numInputs[switchNumber]);
      printf("    Numoutputs      %d (cell %d, pkt %d)\n", numOutputs[switchNumber], numOutCell, numOutPkt);
      printf("    PriorityLevels  %d\n", priorityLevel);   
      printf("    InputAction     %s\n", inputAction);
      printf("    Algorithm       %s\n", switchAlgorithm);
      printf("    Fabric          %s\n", switchFabric);
      printf("    OutputAction    %s\n", outputAction);

      aSwitch = switches[switchNumber] = createSwitch(switchNumber, 
						      numInputs[switchNumber], numOutCell, numOutPkt, priorityLevel);
      

      /*********************************************************/
      /************ Find switch input action *******************/
      /*********************************************************/
      found=0;
      for(i=0; i<NUMINPUTACTIONS; i++)
	{
	  if(strcmp( inputAction, inputActionTable[i].name ) == 0 )
	    {
	      found=1;
	      aSwitch->inputAction = 
		(Cell* (*)()) inputActionTable[i].func; 
	      break;
	    }
	}
      if( !found )
	{
	  fprintf(stderr, "Input Action %s is unknown.\n", 
		  inputAction);
	  exit(1);
	}

      /**********************************************************/
      /****** Extract arguments for INPUT ACTIONS ***************/
      /**********************************************************/
      getFunctionSpecificOptions( 'I', TOPLEVEL_OPTION_DELIMITERS, 
				  argc, argv, 
				  &numArgs, argVector);

      (aSwitch->inputAction)(INPUTACTION_INIT,aSwitch,NULL,NULL,NULL, NULL,
			     numArgs, argVector);

      /*********************************************************/
      /** Find and initialize switch scheduling algorithm ******/
      /*********************************************************/
      found=0;
      for(i=0; i<NUMFABRICS; i++)
	{
	  if(strcmp( switchFabric, fabricTable[i].name ) == 0 )
	    {
	      found=1;
	      aSwitch->fabric.fabricAction = 
		(void (*)()) fabricTable[i].func; 
	      break;
	    }
	}
      if( !found )
	{
	  fprintf(stderr, "Switch fabric %s is unknown.\n", 
		  switchFabric);
	  exit(1);
	}

      getFunctionSpecificOptions( 'F', TOPLEVEL_OPTION_DELIMITERS, 
				  argc, argv, 
				  &numArgs, argVector);
      (aSwitch->fabric.fabricAction)(FABRIC_INIT, aSwitch, numArgs,argVector);

      /*********************************************************/
      /** Find and initialize switch scheduling algorithm ******/
      /*********************************************************/
      found=0;
      for(i=0; i<NUMALGORITHMS; i++)
	{
	  if(strcmp( switchAlgorithm, algorithmTable[i].name ) == 0 )
	    {
	      found=1;
	      aSwitch->scheduler.schedulingAlgorithm = (void (*)()) algorithmTable[i].func; 
	      break;
	    }
	}
      if( !found )
	{
	  aSwitch->scheduler.schedulingAlgorithm =(void (*)())nullSchedulingAlgorithm;
	  fprintf(stderr, "Switch algorithm \"%s\" set to null.\n", 
		  switchAlgorithm);
	}

      getFunctionSpecificOptions( 'A', TOPLEVEL_OPTION_DELIMITERS, 
				  argc, argv, 
				  &numArgs, argVector);
      (aSwitch->scheduler.schedulingAlgorithm)(SCHEDULING_INIT, aSwitch, numArgs, argVector);

      /*********************************************************/
      /************ Find switch output action *******************/
      /*********************************************************/
      found=0;
      for(i=0; i<NUMOUTPUTACTIONS; i++) {
	  if(strcmp( outputAction, outputActionTable[i].name ) == 0 ) {
	      found=1;
	      aSwitch->outputAction = (void (*)()) outputActionTable[i].func; 
	      break;
	    }
	}
      if( !found ) {
	  fprintf(stderr, "Output Action %s is unknown.\n", outputAction);
	  exit(1);
	}
      getFunctionSpecificOptions( 'O', TOPLEVEL_OPTION_DELIMITERS, 
				  argc, argv, 
				  &numArgs, argVector);
      (aSwitch->outputAction)(OUTPUTACTION_INIT,aSwitch,numArgs,argVector);

      /*********************************************************/
      /****** Determine and initialize Traffic algorithm *******/
      /*********************************************************/
      for(input=0; input<aSwitch->numInputs; input++)
	{
	  printf("    Input %d traffic %s\n", input, trafficModel);
	  found=0;
	  for(i=0; i<NUMTRAFFICMODELS; i++)
	    {
	      if(strcmp( trafficModel, trafficModelTable[i].name ) == 0 )
		{
		  found=1;
		  aSwitch->inputBuffer[input]->trafficModel = 
		    (int (*)()) trafficModelTable[i].func; 
		  break;
		}
	    }
	  if( !found )
	    {
	      fprintf(stderr, "Traffic Model %s is unknown.\n", 
		      trafficModel);
	      exit(1);
	    }

	  getFunctionSpecificOptions( 'T', TOPLEVEL_OPTION_DELIMITERS, 
				      argc, argv, 
				      &numArgs, argVector);
	  (aSwitch->inputBuffer[input]->trafficModel)
	    (TRAFFIC_INIT, aSwitch, input, numArgs,argVector);
	}
    }

  for(i=0; i<MAXSTRING; i++)
    free(argVector[i]); 
  free(argVector);

}

/*
	Configure simulation from a file.
	File has FIXED format:

		Numswitches %d
		Switch 0
			Numinputs  %d
			Numoutputs %d
			PriorityLevels %d  (optional)
			InputAction %s  ( parameters of action)
			OutputAction %s ( parameters of action)
			Fabric     %s  ( parameters of fabric)
			Algorithm  %s  ( parameters of algorithm, e.g: "-N 4" )
			Input       TrafficModel       Parameters
			0	    %s                 %s (e.g: "-u 0.5")
			1	    %s                 %s (e.g: "-u 0.5")
			...			...
			Numinputs-1 %s	               %s (e.g: "-u 0.5")
			Stats
				Arrivals	(0,0) (0,1) ... 
				Departures 	(0,0) (0,1) ... 
				Latency		(0,0) (0,1) ... 
				Occupancy	(0,0) (0,1) ... 
			Histograms
				Arrivals	(0,0) (0,1) ... 
				Departures 	(0,0) (0,1) ... 
				Latency		(0,0) (0,1) ... 
				Occupancy	(0,0) (0,1) ... 
		Switch 1
		...
		Switch Numswitches-1

Stats/Histograms: Determines which stats/histograms to gather for general
                  input and output fifos only. 
                  The tuple: (in,out) means inputBuffer[in]->fifo[out].
                  Some statistics are always gathered (e.g. overall cell
                  latency) and are not controllable by the user.
*/
static void configSimulationFile( configFilename, dnumSwitches )
  char *configFilename;
int *dnumSwitches;
{
  Switch *aSwitch;
  struct List *dfifo;

  FILE *fp;
  char aString[MAXSTRING];
  char *histogramTitle=(char*)0;
  int  anInt, switchNumber;
  int  numInputs, numOutputs;
  int priorityLevels=1;    /* default to be 1 */
  int pri, start, numFIFOs;

  int numArgs;
  char **argVector;

  int i, type, input, output, found;
  char switchAlgorithm[MAXSTRING];
  char switchFabric[MAXSTRING];
  char trafficModel[MAXSTRING];
  char inputAction[MAXSTRING];
  char outputAction[MAXSTRING];

  /* Allocate space for argVector pointers */
  argVector = (char **) malloc( MAXSTRING * sizeof(char *) );
  for(i=0; i<MAXSTRING; i++)
    argVector[i] = (char *) malloc( MAXSTRING * sizeof(char) );

  if( (strcmp(configFilename, "-") == 0) 
      || (strcmp(configFilename, "stdin") == 0) )
    fp = stdin;
  else
    fp = fopen(configFilename, "r");

  if( fp == NULL )
    FatalError("configSimulationFile(): couldn't open file.");

  /* Read file */

  /* Read number of switches, ignore lines starting with "#" */
  fscanf(fp, "%s", aString); 
  if( aString[0] == '#' )
  {
        while(fgetc(fp) != '\n');
        fscanf(fp, "%s", aString); 
  }
  if( strcasecmp(aString, "numswitches") != 0 )
    FatalError("First line of config file must be \"NumSwitches\"");
  fscanf(fp, "%d", dnumSwitches);
  printf("\nNumber of switches: %d\n\n", *dnumSwitches);

  /*************************************************************/
  /*********** Create space for all switch pointers ************/
  /*************************************************************/
  switches = (Switch **) malloc( (*dnumSwitches)*sizeof( Switch * ) );

  for( switchNumber=0; switchNumber<*dnumSwitches; switchNumber++ )
    {

      /* Read switch number */
      fscanf(fp, "%s", aString);
      if( strcasecmp(aString, "switch") != 0 )
	FatalError("Switch description must start with \"Switch\"");
      fscanf(fp, "%d", &anInt);
      if( anInt != switchNumber )
	FatalError("Wrong switch number.");
      printf("============================================\n");
      printf("================ Switch %d =================\n", switchNumber);
      printf("============================================\n");

      /* Read number of inputs for this switch */
      fscanf(fp, "%s", aString);
      if( strcasecmp(aString, "numinputs") != 0 )
	FatalError("Expected \"Numinputs\"");
      fscanf(fp, "%d", &numInputs);

      /* Read number of outputs for this switch */
      fscanf(fp, "%s", aString);
      if( strcasecmp(aString, "numoutputs") != 0 )
	FatalError("Expected \"Numoutputs\"");
      fscanf(fp, "%d", &numOutputs);

      /* Read number of priorities and !inputaction! for this switch */
      fscanf(fp, "%s", aString);
      if( strcasecmp(aString, "prioritylevels") == 0)
	{
	  fscanf(fp, "%d", &priorityLevels);
	  fscanf(fp, "%s", aString);
	  if( strcasecmp(aString, "inputaction") != 0 )
	    FatalError("Expected \"InputAction\"");
	  fscanf(fp, "%s", inputAction);
	}
      else if(strcasecmp(aString, "inputaction") ==0)
	  fscanf(fp, "%s", inputAction);
      else
	  FatalError("Expected \"InputAction\"");

      /**********************************************************/
      /******************* Create switch ************************/
      /**********************************************************/
      printf("Creating switch with %d inputs, %d outputs and %d priorities\n", 
	     numInputs, numOutputs, priorityLevels);
      aSwitch = switches[switchNumber] = createSwitch(switchNumber,
						      numInputs, numOutputs, priorityLevels);
      

      /**********************************************************/
      /************ Set input action  ******************/
      /**********************************************************/

      printf("InputAction: %s\n", inputAction);
      /* Find input action */
      found=0;
      for(i=0; i<NUMINPUTACTIONS; i++)
	{
	  if(strcmp( inputAction, inputActionTable[i].name ) == 0 )
	    {
	      found=1;
	      aSwitch->inputAction = 
		(Cell* (*)()) inputActionTable[i].func; 
	      break;
	    }
	}
      if( !found )
	{
	  fprintf(stderr, "Input Action %s is unknown.\n", 
		  inputAction);
	  exit(1);
	}
      parseRestOfLine( fp, &numArgs, argVector );
      (aSwitch->inputAction)(INPUTACTION_INIT,aSwitch,NULL,NULL,NULL, NULL,
			     numArgs,argVector);

      /**********************************************************/
      /************ Read and set output action  ******************/
      /**********************************************************/
      /* Read switch output action */
      fscanf(fp, "%s", aString);
      if( strcasecmp(aString, "outputaction") != 0 )
	FatalError("Expected \"OutputAction\"");
      fscanf(fp, "%s", outputAction);

      printf("OutputAction: %s\n", outputAction);
      /* Find output action */
      found=0;
      for(i=0; i<NUMOUTPUTACTIONS; i++)
	{
	  if(strcmp( outputAction, outputActionTable[i].name ) == 0 )
	    {
	      found=1;
	      aSwitch->outputAction = 
		(void (*)()) outputActionTable[i].func; 
	      break;
	    }
	}
      if( !found )
	{
	  fprintf(stderr, "Output Action %s is unknown.\n", 
		  outputAction);
	  exit(1);
	}
      parseRestOfLine( fp, &numArgs, argVector );
      (aSwitch->outputAction)(OUTPUTACTION_INIT,aSwitch,numArgs,argVector);

      /**********************************************************/
      /************ Read and set switch fabric ******************/
      /**********************************************************/
      /* Read switch fabric */
      fscanf(fp, "%s", aString);
      if( strcasecmp(aString, "fabric") != 0 )
	FatalError("Expected \"Fabric\"");
      fscanf(fp, "%s", switchFabric);

      printf("Fabric: %s\n", switchFabric);
      /* Find and initialize switch fabric */
      found=0;
      for(i=0; i<NUMFABRICS; i++)
	{
	  if(strcmp( switchFabric, fabricTable[i].name ) == 0 )
	    {
	      found=1;
	      aSwitch->fabric.fabricAction = 
		(void (*)()) fabricTable[i].func; 
	      break;
	    }
	}
      if( !found )
	{
	  fprintf(stderr, "Switch fabric %s is unknown.\n", 
		  switchFabric);
	  exit(1);
	}
      parseRestOfLine( fp, &numArgs, argVector );
      (aSwitch->fabric.fabricAction)(FABRIC_INIT, aSwitch, numArgs, argVector);
      /**********************************************************/
      /************ Read and set switch algorithm ***************/
      /**********************************************************/
      /* Read switch algorithm */
      fscanf(fp, "%s", aString);
      if( strcasecmp(aString, "algorithm") != 0 )
	FatalError("Expected \"Algorithm\"");
      fscanf(fp, "%s", switchAlgorithm);

      printf("Switch Scheduling Algorithm: %s\n", switchAlgorithm);
      /* Find and SCHEDULING_INIT switch algorithm */
      found=0;
      for(i=0; i<NUMALGORITHMS; i++)
	{
	  if(strcmp( switchAlgorithm, algorithmTable[i].name ) == 0 )
	    {
	      found=1;
	      aSwitch->scheduler.schedulingAlgorithm = (void (*)()) algorithmTable[i].func; 
	      break;
	    }
	}
      if( !found )
	{
	  fprintf(stderr, "Switch algorithm \"%s\" set to null.\n", 
		  switchAlgorithm);
	  aSwitch->scheduler.schedulingAlgorithm =(void (*)())nullSchedulingAlgorithm;
	}
      parseRestOfLine( fp, &numArgs, argVector );
      (aSwitch->scheduler.schedulingAlgorithm)(SCHEDULING_INIT, aSwitch, numArgs, argVector);

      /********************************************************************/
      /***** For each input: Read and set traffic algorithm ***************/
      /********************************************************************/
      for( input=0; input<aSwitch->numInputs; input++ )
	{
	  /* Read and set traffic algorithm */
	  fscanf(fp, "%d", &anInt);
	  if( anInt != input )
	    {
	      fprintf(stderr, "Wrong input number: %d, expected: %d", 
		      anInt, input);
	      exit(1);
	    }
	  fscanf(fp, "%s", trafficModel);

	  found=0;
	  for(i=0; i<NUMTRAFFICMODELS; i++)
	    {
	      if(strcmp( trafficModel, trafficModelTable[i].name ) == 0 )
		{	
		  found=1;
		  aSwitch->inputBuffer[input]->trafficModel =
		    (int (*)()) trafficModelTable[i].func;
		  break;
		}
	    }
	  printf("Input: %d  Traffic model: %s\n", input, trafficModel);
	  if( !found )
	    {
	      fprintf(stderr, "Traffic Model %s is unknown.\n",
		      trafficModel);
	      exit(1);
	    }
	  parseRestOfLine( fp, &numArgs, argVector );
	  (aSwitch->inputBuffer[input]->trafficModel)
	    (TRAFFIC_INIT, aSwitch, input, numArgs, argVector);
	}

      /**********************************************************/
      /********* Read which stats to create and reset ***********/
      /**********************************************************/
      /*
	Stats
	Arrivals 	(0,0) (0,1) ... 4 7
	Departures 	(0,0) (0,1) ... 4 7
	Latency		(0,0) (0,1) ... 4 7
	Occupancy	(0,0) (0,1) ... 4 7
	*/
      /* Read Stats Line */
      fscanf(fp, "%s", aString);
      if( strcasecmp(aString, "stats") != 0 )
	FatalError("Expected \"Stats\"");
      printf("\nStatistics Enabled for switch: %d\n", aSwitch->switchNumber);
      printf("---------------------------------\n");

      /************************************************/
      /**************** Read Stats Line ***************/
      /************************************************/
      for( type=0; type<NUM_LIST_STATS_TYPES; type++ )
	{
	  switch(type)
	    {
	    case LIST_STATS_TA_OCCUPANCY:
	      fscanf(fp, "%s", aString);
	      if( strcasecmp(aString, "occupancy") != 0 )
		FatalError("Expected \"Occupancy\"");
	      printf("    Occupancy Statistics: \n");
	      break;
	    case LIST_STATS_ARRIVALS:
	      fscanf(fp, "%s", aString);
	      if( strcasecmp(aString, "arrivals") != 0 )
		FatalError("Expected \"Arrivals\"");
	      printf("    Arrival Statistics: \n");
	      break;
	    case LIST_STATS_DEPARTURES:
	      fscanf(fp, "%s", aString);
	      if( strcasecmp(aString, "departures") != 0 )
		FatalError("Expected \"Departures\"");
	      printf("    Departures Statistics: \n");
	      break;
	    case LIST_STATS_LATENCY:
	      fscanf(fp, "%s", aString);
	      if( strcasecmp(aString, "latency") != 0 )
		FatalError("Expected \"Latency\"");
	      printf("    Latency Statistics: \n");
	      break;
	    default:
	      break;
	    }


	  /* parseTuples returns each input,output pair in turn that */
	  /* it finds before EOL or EOF. */	
	  /* If input==NONE,then refers to an output only. */
	  /* If output==NONE,then refers to multicast. */
	  /* If input==NONE,output==NONE, neither input or output */
	  while( parseTuples(fp, &input, &output) != EOF )
	    {	
	      /* Check range of input and output values */
	      if( (input!=NONE) && (input>aSwitch->numInputs) )
		{
		  printf("    WARNING: there is no input %d\n", input);
		  continue;
		}
	      if( (output!=NONE) && (output>aSwitch->numOutputs) )
		{
		  printf("    WARNING: there is no output %d\n", output);
		  continue;
		}
	      if( (input != NONE) && (output != NONE)  )
		{
		  /* It's an input fifo */
		  /* Enable statistics. */
		  if(input==ALL)
		    { 
		      for(input=0;input<aSwitch->numInputs;input++) 
			{
			  if( output == ALL )
			    {
			      numFIFOs = aSwitch->numPriorities * aSwitch->numOutputs;   
			      for(output=0; output<numFIFOs; output++)
				{
				  enableListStats(
						  aSwitch->inputBuffer[input]->fifo[output],type);
				}
			    }
			  else
			    {
			      start = output*aSwitch->numPriorities;
			      for(pri=start; pri<start+aSwitch->numPriorities; pri++)			    
 				enableListStats(
						aSwitch->inputBuffer[input]->fifo[pri],type);
			      printf("      Enabled for i/p buffers (*,%d)\n", output);
			    }
			}
		      if(output==ALL)
			printf("      Enabled for i/p buffers (*,*)\n");
		    } /* end of if (input==ALL) */
		  else
		    {
		      if( output == ALL )
			{
			  numFIFOs = aSwitch->numOutputs * aSwitch->numPriorities;
			  for(output=0; output<numFIFOs; output++)
			    {
			      enableListStats(
					      aSwitch->inputBuffer[input]->fifo[output],
					      type);
			    }
			  printf("      Enabled for i/p buffers (%d,*)\n",  input);
			}
		      else
			{
			  start = aSwitch->numPriorities * output;       
			  for(pri = start; pri<start+aSwitch->numPriorities; pri++)
			    enableListStats(
					    aSwitch->inputBuffer[input]->fifo[pri],type);
			  printf("      Enabled for i/p buffer (%d,%d)\n", input, output);
			}
		    }
		} /* end if (input!=NONE && output !=NONE) */
	      else if( (output != NONE)  )
		{
		  /* It's an output fifo */
		  /* Enable statistics. */
		  if( output == ALL )
		    {
		      for(output=0; output<aSwitch->numOutputs; output++)
			for(pri=0;pri<aSwitch->numPriorities;pri++)
			{
			  enableListStats(aSwitch->outputBuffer[output]->fifo[pri],
					  type);
			}
		      printf("      Enabled for all o/p buffers\n");
		    }
		  else
		    {
		      for(pri=0;pri<aSwitch->numPriorities;pri++)
			enableListStats(aSwitch->outputBuffer[output]->fifo[pri],
				      type);
		      printf("      Enabled for o/p buffer %d\n", output);
		    }
		}
	      else if( (input != NONE) && (output==NONE)  )
		{
		  /* output == NONE => MULTICAST */
		  if( input == ALL )
		    {
		      printf("      Enabled mcast for all i/p buffers\n");
		      for(input=0;input<aSwitch->numInputs;input++)
			for(pri=0;pri<aSwitch->numPriorities;pri++)
			  {
			    enableListStats(
					    aSwitch->inputBuffer[input]->mcastFifo[pri], type);
			  }
		    }
		  else
		    {
		      for(pri=0;pri<aSwitch->numPriorities;pri++)
			enableListStats(aSwitch->inputBuffer[input]->mcastFifo[pri],
					type);
		      printf("      Enabled mcast for i/p %d\n", input);
		    }
		}
	    }
	
	}
      
      /**********************************************************/
      /********* Read which histograms to create and reset ***********/
      /**********************************************************/
      /*
	Histograms
	Arrivals 	(0,0) (0,1) ... 4 7
	Departures 	(0,0) (0,1) ... 4 7
	Latency		(0,0) (0,1) ... 4 7
	Occupancy	(0,0) (0,1) ... 4 7
	*/
      /* Read Histograms Line */
      fscanf(fp, "%s", aString);
      if( strcasecmp(aString, "histograms") != 0 )
	FatalError("Expected \"Histograms\"");

      /**********************************************************/
      /**************** Read Histogram Lines ********************/
      /**********************************************************/
      for( type=0; type<NUM_LIST_HISTOGRAM_TYPES; type++ )
	{
	  switch(type)
	    {
	    case LIST_HISTOGRAM_TIME:
	      fscanf(fp, "%s", aString);
	      if( strcasecmp(aString, "occupancy") != 0 )
		FatalError("Expected \"Occupancy\"");
	      printf("    Occupancy Histogram: \n");
	      histogramTitle = "Time Average Queue Occupancy";
	      break;
	    case LIST_HISTOGRAM_ARRIVALS:
	      fscanf(fp, "%s", aString);
	      if( strcasecmp(aString, "arrivals") != 0 )
		FatalError("Expected \"Arrivals\"");
	      printf("    Arrival Histogram: \n");
	      histogramTitle = "Occupancy seen by Arrivals";
	      break;
	    case LIST_HISTOGRAM_DEPARTURES:
	      fscanf(fp, "%s", aString);
	      if( strcasecmp(aString, "departures") != 0 )
		FatalError("Expected \"Departures\"");
	      printf("    Departures Histogram: \n");
	      histogramTitle = "Occupancy seen by Departures";
	      break;
	    case LIST_HISTOGRAM_LATENCY:
	      fscanf(fp, "%s", aString);
	      if( strcasecmp(aString, "latency") != 0 )
		FatalError("Expected \"Latency\"");
	      printf("    Latency Histogram: \n");
	      histogramTitle = "Latency Through Queue";
	      break;
	    }

	  /* parseTuples returns each input,output pair in turn that */
	  /* it finds before EOL or EOF. */	
	  /* If input==NONE,then refers to an output only. */
	  /* If input==NONE,output==NONE, neither input or output */
	  while( parseTuples(fp, &input, &output) != EOF )
	    {	
	      /* Check range of input and output values */
	      if( (input!=NONE) && (input>aSwitch->numInputs) )
		{
		  printf("    WARNING: there is no input %d\n", input);
		  continue;
		}
	      if( (output!=NONE) && (output>aSwitch->numOutputs) )
		{
		  printf("    WARNING: there is no output %d\n", output);
		  continue;
		}
	      /* Check range of input and output values */
	      if( (input!=NONE) && (input>aSwitch->numInputs) )
		{
		  printf("    WARNING: there is no input %d\n", input);
		  continue;
		}
	      if( (output!=NONE) && (output>aSwitch->numOutputs) )
		{
		  printf("    WARNING: there is no output %d\n", output);
		  continue;
		}
	
	      if( (input != NONE) && (output != NONE)  )
		{
		  /* It's an input fifo */
		  if(input == ALL ) 
		    {
		      for(input =0;input<aSwitch->numInputs; input++)
			{
			  if( output == ALL )
			    {
			      numFIFOs = aSwitch->numOutputs * aSwitch->numPriorities;
			      for(output=0; output<numFIFOs; output++)
				{
				  dfifo = aSwitch->inputBuffer[input]->fifo[output];
				  initListHistogram(dfifo, histogramTitle,
						    type, HISTOGRAM_STATIC, HISTOGRAM_STEP_LOG,
						    INPUT_FIFO_NUM_BINS, INPUT_FIFO_MIN_BIN,
						    INPUT_FIFO_BIN_STEPSIZE);
				  enableListHistogram(
						      aSwitch->inputBuffer[input]->fifo[output], type);
				}
			      printf("      Enabled for i/p buffers (%d,*)\n", 
				     input);
			    }
			  else
			    {
			      /* Enable time average occupancy histogram. */
			      start = output * aSwitch->numPriorities;
			      for(pri=start;pri<start+aSwitch->numPriorities; pri++)
				{
				  dfifo = aSwitch->inputBuffer[input]->fifo[pri];
				  initListHistogram(dfifo, histogramTitle,
						    type, HISTOGRAM_STATIC, HISTOGRAM_STEP_LOG,
						    INPUT_FIFO_NUM_BINS, INPUT_FIFO_MIN_BIN,
						    INPUT_FIFO_BIN_STEPSIZE);
				  enableListHistogram(
						      aSwitch->inputBuffer[input]->fifo[pri], type);
				}
			      printf("      Enabled for i/p buffer (%d,%d)\n",
				     input, output);
			    }
			}
		    }
		  else
		    {	
		      /* input != ALL */
		      if( output == ALL )
			{
			  numFIFOs = aSwitch->numOutputs * aSwitch->numPriorities;
			  for(output=0; output<numFIFOs; output++)
			    {
			      dfifo = aSwitch->inputBuffer[input]->fifo[output];
			      initListHistogram(dfifo, histogramTitle,
						type, HISTOGRAM_STATIC, HISTOGRAM_STEP_LOG,
						INPUT_FIFO_NUM_BINS, INPUT_FIFO_MIN_BIN,
						INPUT_FIFO_BIN_STEPSIZE);
			      enableListHistogram(dfifo, type);
			    }
			  printf("      Enabled for i/p buffers (%d,*)\n", 
				 input);
			}
		      else
			{
			  start = output * aSwitch->numPriorities;
			  for(pri=start;pri<start+aSwitch->numPriorities; pri++)
				{
				  dfifo = aSwitch->inputBuffer[input]->fifo[pri];
				  initListHistogram(dfifo, histogramTitle,
						    type, HISTOGRAM_STATIC, HISTOGRAM_STEP_LOG,
						    INPUT_FIFO_NUM_BINS, INPUT_FIFO_MIN_BIN,
						    INPUT_FIFO_BIN_STEPSIZE);
				  enableListHistogram(dfifo, type);
				  
				  printf("      Enabled for i/p buffer (%d,%d)\n", input, output);
				}
			}
		    }
		} /* end if (input!=NONE && output !=NONE) */
	      else if( output != NONE )
		{
		  /* It's an output fifo */                 
		  if( output == ALL )
		    {
		      for(output=0; output<aSwitch->numOutputs; output++)
			for(pri=0;pri<aSwitch->numPriorities;pri++)
			  {
			    /* Enable time average occupancy histogram. */
			    dfifo = aSwitch->outputBuffer[output]->fifo[pri];
			    initListHistogram(dfifo, histogramTitle,
					      type,
					      HISTOGRAM_STATIC, HISTOGRAM_STEP_LOG,
					      OUTPUT_FIFO_NUM_BINS, OUTPUT_FIFO_MIN_BIN,
					      OUTPUT_FIFO_BIN_STEPSIZE);
			    enableListHistogram(aSwitch->outputBuffer[output]->fifo[pri],
						type);
			  }
		      printf("      Enabled for all o/p buffers\n");
		    }
		  else
		    {
		      /* Enable time average occupancy histogram. */
		      for(pri=0;pri<aSwitch->numPriorities; pri++)            /* TL */
			{
			  dfifo = aSwitch->outputBuffer[output]->fifo[pri];
			  initListHistogram(dfifo, histogramTitle,
					    type,
					    HISTOGRAM_STATIC, HISTOGRAM_STEP_LOG,
					    OUTPUT_FIFO_NUM_BINS, OUTPUT_FIFO_MIN_BIN,
					    OUTPUT_FIFO_BIN_STEPSIZE);
			  enableListHistogram(aSwitch->outputBuffer[output]->fifo[pri],
					      type);
			}
		    }
		}
	      else if( (input!=NONE) && (output==NONE))
		{
		  /* MULTICAST */
		  if(input==ALL)
		    {
		      for(input=0;input<aSwitch->numInputs;input++)
			for(pri=0;pri<aSwitch->numPriorities;pri++)
			  {
			    dfifo = aSwitch->inputBuffer[input]->mcastFifo[pri];
			    initListHistogram(dfifo, histogramTitle,
					      type, HISTOGRAM_STATIC, HISTOGRAM_STEP_LOG,
					      INPUT_FIFO_NUM_BINS, INPUT_FIFO_MIN_BIN,
					      INPUT_FIFO_BIN_STEPSIZE);
			    enableListHistogram(dfifo,type);
			  }
		      printf("      Enabled for all mcast i/p buffers\n");
		    }
		  else
		    {
		      for(pri=0;pri<aSwitch->numPriorities;pri++)
			{
			  dfifo = aSwitch->inputBuffer[input]->mcastFifo[pri];
			  initListHistogram(dfifo, histogramTitle,
					    type, HISTOGRAM_STATIC, HISTOGRAM_STEP_LOG,
					    INPUT_FIFO_NUM_BINS, INPUT_FIFO_MIN_BIN,
					    INPUT_FIFO_BIN_STEPSIZE);
			  enableListHistogram(dfifo,type);
			}
		      printf("      Enabled for mcast i/p buffer %d\n",input);
		    }
		}
	    }
	}
      fflush(stdout);
		
    }

  /* Free malloc'd space for argVector */
  for(i=0; i<MAXSTRING; i++)
    free(argVector[i]);
  free(argVector);
}

/*************************************************************/
/* Read from input fp until '\n' or EOF  is reached.         */
/* If a pair: (a,b) is found, set *input=a, *output=b.       */
/* If a single integer is found, set *input=NONE, *output=a. */
/* If no more singles/pairs, return EOF.                     */
/*************************************************************/
static int parseTuples( fp, input, output )
  FILE *fp;
int *input;
int *output;
{
  int c;

  c = getc(fp);
  switch(c)
    {
    case '\n':
    case EOF:
      return(EOF);
      break;
    case '(':
      /* Beginning of a tuple. */
      while( (c=getc(fp)) == ' ');
      switch(c)
	{
	case '*':
	  *input = ALL;
	  break;
	default:
	  ungetc(c, fp);
	  fscanf(fp, "%d", input);
	  break;
	}

      /* Read up to ',' seperator */
      while( (c=getc(fp)) != ',');

      /* Read to check whether *all* outputs for this input. */
      while( (c=getc(fp)) == ' ');
      switch(c)
	{
	case '*':
	  while( (c=getc(fp)) != ')');
	  *output = ALL;
	  return(1);
	case 'm':
	case 'M':
	  /* Multicast */
	  while( (c=getc(fp)) != ')');
	  *output = NONE;
	  return(1);
	default:
	  ungetc(c, fp);
	  fscanf(fp, "%d", output);
	  while( (c=getc(fp)) != ')');
	  return(1);
	}
      break;
    case '0':
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
    case '7':
    case '8':
    case '9':
      /* Put the char back and read the whole integer. */
      /* A single integer => an output. */
      ungetc(c, fp);
      fscanf(fp, "%d", output);
      *input=NONE;
      return(1);
    case '*':
      *input  = NONE;
      *output = ALL;
      return(1);
    default:
      *input=NONE;
      *output=NONE;
      return(1);
    }
}

/*
	Read the rest of the line.
	Break into seperate words and place into argVector.
	Count # of args and place in numArgs
*/
static void parseRestOfLine( fp, numArgs, argVector )
  FILE *fp;
int *numArgs;
char **argVector;
{
  char line[MAXSTRING];
  char *aWord;
  int i=0;


  /* Read rest of line */
  /* Remove leading white space */
  do {
    fread(&line[0], 1, 1, fp);
  } while(line[0] == ' ' || line[0] == '\t');
  i=1;
  if( line[0] != '\n' )
    do {
      fread(&line[i], 1, 1, fp);
    } while( line[i++] != '\n' );
  line[--i] = '\0';

  if(debug_sim)
    printf("Line: %s\n", line);

  /* Initialize argVector */
  strcpy(argVector[0], "nothing");

  /* Read first word from rest of line */
  if( (aWord = (char *)strtok( line, " ")) != NULL)
    *numArgs = 2;
  else
    {
      *numArgs = 1;
      return;
    }
  strcpy( argVector[1], aWord );

  if(debug_sim)
    printf("Word: %s\n", aWord);

  while( (aWord = (char *)strtok( NULL, " ")) != NULL )
    {
      strcpy( argVector[*numArgs], aWord );
      if(debug_sim)
	printf("Word: %s\n", aWord);
      (*numArgs)++;
    }
  *argVector[*numArgs] = 0;

  if(debug_sim)
    for(i=0; i<*numArgs; i++)
      printf("Arg: %d, %s\n", i, argVector[i]);

}

static void
getFunctionSpecificOptions( startOpt, endChars, argc, argv, numOpts, argVector)
  char startOpt;			/* First option to look for. */
char *endChars;			/* Possible ending options to look for. */
int argc;				/* Number of options to parse. */
char **argv;			/* Options to be parsed. */
int *numOpts;			/* Return value, allocated by caller. */
char **argVector;		/* Return value, allocated by caller. */
{
  /* Find "-startOpt". This is the start of the options for this function */
  /* Find one "-endChar" from endChars.     */
  /* This determines the number of options. */

  char startOptString[3];
  char  **endOptString;
  int numEndingStrings;
  int i, opt;
  int startOptNumber=0;

	/* Allocate one string for each ending option. */
  numEndingStrings = strlen(endChars);
  endOptString = (char **)  malloc(sizeof(char *) * numEndingStrings);
  for(i=0; i<numEndingStrings; i++)
    {
      endOptString[i] = (char *) malloc( sizeof(char) * 3 );
      sprintf(endOptString[i], "-%c", endChars[i]);
      if( debug_sim )
	printf("Will search for ending string %s\n", endOptString[i]);
    }


  sprintf(startOptString, "-%c", startOpt);

  for( opt=1; opt<argc; opt++ )
    if( strcmp(argv[opt], startOptString) == 0 )
      {
	startOptNumber = opt;
	break;
      }

  if( startOptNumber != 0 )
    {
      /* Found first option */
      /* Find first occurence of option from endOptString[] */
      for(opt = startOptNumber + 1; opt<argc; opt++)
	{
	  /* Copy arguments into new argVector */
	  strcpy( argVector[opt - (startOptNumber + 1)], argv[opt]);

	  for(i=0; i<numEndingStrings; i++)
	    {
	      if( strcmp(argv[opt], endOptString[i]) == 0 )
		{
		  *numOpts = opt - (startOptNumber + 1);
		  goto end;
		}
	    }
	}
      /* Found startOptString, but not endOptString. */
      *numOpts = argc - (startOptNumber + 1);
    }
  else
    {
      /* Didn't find startOptString, therefore no options. */
      argVector[0][0] = 0;
      *numOpts = 0;
    }

end:
  for(i=0; i<numEndingStrings; i++)
    free(endOptString[i]);
  free(endOptString);  /* Added - Sundar */
  return;

}

/*****************************************************/

time_t timeDiff(time2, time1)
  time_t time2, time1;
{
  return(time2-time1);
}

/*****************************************************/
static int
skip(skipString, index, argc, argv)
  char *skipString;
int index;
int argc;
char **argv;
{
  int newindex, i, numEndings;
  char tmpString[3];

  numEndings = strlen(skipString);

  for(newindex=index; newindex<argc; newindex++)
    {
      for(i=0; i<numEndings; i++)
	{
	  tmpString[0] = '-';
	  tmpString[1] = skipString[i];
	  tmpString[2] = '\0';
	  if(!strcmp(argv[newindex], tmpString))
	    {
	      printf("Skip to '%s'\n", tmpString);
	      return(newindex);
	    }
	}
    }
  return(argc);
}
