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
#include "traffic.h"
#include "inputAction.h"
#include <string.h>

/************************************************/
/* Trace file format:							*/
/*		TIME(unsigned long) VCI(long)			*/
/*		TIME(unsigned long) VCI(long)			*/
/*		....                ...					*/
/*		TIME(unsigned long) VCI(long)			*/
/*		"STOP" (optional)						*/
/* STOP => end simulation when this trace file	*/
/*			completes.							*/
/************************************************/

typedef struct {
  FILE *fp;	/* Pointer to trace file */
  unsigned long nextCellTime;	/* Time of next cell from trace file.       */
  /* Used as a lookahead to speed up polling. */
  unsigned long numCellsGenerated;
	
  char traceFileName[MAXSTRING];
  int  lineNumber;     /* Line number being read by trace file. */
  int  fileCompleted;
} TraceTraffic;

static int readCellTime();
static long readCellVCI();

/* Trace file: reads <time,vci> from file (must be specified) until */
/* EOF is reached or simulation stops. */
int
trace(action, aSwitch, input, argc, argv)
  TrafficAction action;
Switch *aSwitch;
int input;
int argc;
char **argv;
{

  TraceTraffic *traffic;
  Cell *aCell;
  int output;

  switch( action )
    {	
    case TRAFFIC_USAGE:
      fprintf(stderr, "Options for \"trace\" traffic model:\n");
      fprintf(stderr, "   \"trace\" can not be called from command line option\n");
      break;
    case TRAFFIC_INIT:
      {
	char c;

	extern int optind;
	extern int optopt;
	extern int opterr;
	extern char *optarg;
	int fflag=NO;

	optind=1;
	opterr=0;

	if( debug_traffic) 
	  printf("Traffic init for switch %d input %d\n", aSwitch->switchNumber, input);

	traffic = (TraceTraffic *) malloc(sizeof(TraceTraffic));
	aSwitch->inputBuffer[input]->traffic = (void *) traffic;


	while( (c = getopt(argc, argv, "f:")) != EOF)
	  switch(c)
	    {
	    case 'f':
	      fflag = YES;
	      strcpy(traffic->traceFileName, optarg);
	      break;
	    case '?':
	      fprintf(stderr, "-------------------------------\n");
	      fprintf(stderr, "trace: Unrecognized option -%c\n", optopt);
	      trace(TRAFFIC_USAGE);
	      fprintf(stderr, "--------------------------------\n");
	      exit(1);
	    default:
	      break;
	    }
	if( fflag == NO )
	  {
	    fprintf(stderr, "MUST specify trace file name\n");
	    exit(1);
	  }

	/* Open trace file. */
	traffic->fp = fopen(traffic->traceFileName, "r");
	if( !traffic->fp )
	  {
	    perror("Trace:");
	    fprintf(stderr, "Could not open trace file %s\n", 
		    traffic->traceFileName);
	    exit(1);
	  }

	/* Initialize traffic structure */
	traffic->numCellsGenerated = 0;
	traffic->lineNumber = 1;
	traffic->fileCompleted = 0;

	/* Read time of first cell. */
	readCellTime(traffic->fp, traffic);
		
	break;
      }
    case TRAFFIC_GENERATE:
      {
	if( debug_traffic)
	  printf("		GEN_TRAFFIC: ");
	traffic = (TraceTraffic *)aSwitch->inputBuffer[input]->traffic;

	/* If file has been completed or if it is not time for */
	/* the next cell, then return */
	if( traffic->fileCompleted || traffic->nextCellTime > now )
	  return(CONTINUE_SIMULATION);

	/* Schedule cell. */
	output = readCellVCI(traffic->fp);

	if(debug_traffic) 
	  printf("Switch %d,  Input %d, has new cell for %d\n", aSwitch->switchNumber, input, output);
	aCell = createCell(output, UCAST, DEFAULT_PRIORITY);	
	traffic->numCellsGenerated++;

	/* Execute the switch inputAction to accept cell */
	/* YOUNGMI: BUG FIX */
	(aSwitch->inputAction)(INPUTACTION_RECEIVE, aSwitch, input, aCell, NULL, NULL, NULL, NULL);

	/* Read time of first cell. */
	switch(readCellTime(traffic->fp, traffic))
	  {
	  case STOP_SIMULATION:
	    traffic->fileCompleted = 1;
	    printf("Simulation stopped in file \"%s\", input %d\n",
		   traffic->traceFileName, input);
	    return(STOP_SIMULATION);
	  case EOF:
	    traffic->fileCompleted = 1;
	    return(EOF);
	  default:
	    break;
	  }

	if( traffic->nextCellTime <= now )
	  {
	    fprintf(stderr, "Time error in trace file %s at line %d\n", 
		    traffic->traceFileName, traffic->lineNumber);
	    fprintf(stderr, "Time now: %lu. Time of cell: %lu\n", 
		    now, traffic->nextCellTime);
	    exit(1);
	  }

	break;
      }
    case REPORT_TRAFFIC_STATS:
      {
	traffic = (TraceTraffic *)aSwitch->inputBuffer[input]->traffic;
	printf("  %d  trace  %f\n", input,
	       (double)traffic->numCellsGenerated/(double)now);
	break;
      }
    }

  return(CONTINUE_SIMULATION);
}

/* Read cell time from trace file, ignoring comment lines */
static int
readCellTime(fp, traffic)
  FILE *fp;
TraceTraffic *traffic;
{
  char c;

  /* Check for and ignore comment lines. */
  c = getc(fp);
  if( c == '#' )
    {
      while( ( (c=getc(fp)) != '\n') && (c!=EOF));
      traffic->lineNumber++;
      return( readCellTime(fp, traffic) );
    }
  else if( c == '\n' )
    {
      traffic->lineNumber++;
      return( readCellTime(fp, traffic) );
    }
  else if( c == EOF )
    return(EOF);
  else if( c == 'S' )
    return(STOP_SIMULATION);
  ungetc(c, fp);

  /* Read cell time */
  if( !fscanf(fp, "%lu", &traffic->nextCellTime) )
    {
      fprintf(stderr, "Error reading time from trace file %s line %d\n",
	      traffic->traceFileName, traffic->lineNumber);
      exit(1);
    }
  return(CONTINUE_SIMULATION);
}

/* Read VCI from trace file */
static long 
readCellVCI(fp, traffic)
  FILE *fp;
TraceTraffic *traffic;
{
  long vci;

  /* Read cell VCI */
  if( !fscanf(fp, "%lu", &vci) )
    {
      fprintf(stderr, "Error reading vci from trace file %s line %d\n",
	      traffic->traceFileName, traffic->lineNumber);
      exit(1);
    }

  return(vci);
}
