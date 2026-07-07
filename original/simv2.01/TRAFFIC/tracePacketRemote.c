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



#include <signal.h>
#include <sys/types.h>
#include <sys/time.h>
#include "sim.h"
#include "traffic.h"
#include "inputAction.h"

#include "trace.h"

/************************************************************/
/* Trace Packet file format:	               				*/
/*		LengthInCells (int) TimeInCells(double) VCI(u_long)	*/
/************************************************************/

typedef struct {
  int fd;	/* file descriptor for reading from remote broker */

  struct TracePacket packet;

  unsigned long numCellsLeft;
  /* Number of cells left to be sent for current packet */

  unsigned long numCellsGenerated;

  int period;			/* How often traffic is called. Scales "now" */
  int offset;			/* Offset added to vci to uniformize destination */
	
} TraceTraffic;

static int readPacket();

/* Trace file: reads <time,vci> from file (must be specified) until */
/* EOF is reached or simulation stops. */
int
tracePacketRemote(action, aSwitch, input, argc, argv)
  TrafficAction action;
Switch *aSwitch;
int input;
int argc;
char **argv;
{

  TraceTraffic *traffic;
  Cell *aCell;
  unsigned int output;
  unsigned int vci;
  char *filename, *hostname;

  switch( action )
    {	
    case TRAFFIC_USAGE:
      fprintf(stderr, "Options for \"tracePacketRemote\" traffic model:\n");
      fprintf(stderr, " \"tracePacketRemote\" can not be called from command line option\n");
      break;
    case TRAFFIC_INIT:
      {
	int c;
	int i,j;
	char *pos;
	extern int optind;
	extern int optopt;
	extern int opterr;
	extern char *optarg;
	int fflag=NO;
	int hflag=NO;
	int pflag=NO;

	optind=1;
	opterr=0;

	if( debug_traffic)
	  printf("Traffic init for switch %d input %d\n", 
		 aSwitch->switchNumber, input);

	traffic = (TraceTraffic *) malloc(sizeof(TraceTraffic));
	aSwitch->inputBuffer[input]->traffic = (void *) traffic;
	traffic->period=1;

	for(i=0;i<=argc;i++)
	  {
	    c = getopt(argc, argv, "f:p:h:");
	    switch(c)
	      {
	      case 'p':
		pflag = YES;
		traffic->period = atoi(optarg);
		break;
	      case 'h':
		hflag = YES;
		hostname = strdup(optarg);
		break;
	      case 'f':
		fflag = YES;
		filename = strdup(optarg);
		break;
	      default:
		optind++; 
		break;
	      }
	  }
	if( fflag == NO )
	  {
	    fprintf(stderr, "MUST specify trace remote filename\n");
	    exit(1);
	  }
	if( hflag == NO )
	  {
	    fprintf(stderr, "MUST specify trace hostname\n");
	    exit(1);
	  }

	printf("Hostname %s\n", hostname);
	printf("Filename %s\n", filename);

	traffic->fd = remoteOpen(hostname, filename);

	traffic->offset = lrand48();

	/* Read next packet from trace file. */
	readPacket(traffic->fd, &traffic->packet);		
	printf("First packet: ");
	writePacket(stdout, traffic);

	/* Initialize traffic structure */
	traffic->numCellsGenerated = 0;
	traffic->numCellsLeft = 0;
		
	break;
      }
    case TRAFFIC_GENERATE:
      {
	if( debug_traffic)
	  printf("		GEN_TRAFFIC: ");
	traffic = (TraceTraffic *)aSwitch->inputBuffer[input]->traffic;

	/* If no more cells to send and it is not time for the next */
	/* packet, then return */
	if( !(traffic->numCellsLeft) && 
	    (traffic->period*traffic->packet.time > (double) now) )
	  return(CONTINUE_SIMULATION);

	/* New packet? */
	if( !(traffic->numCellsLeft) && 
	    (traffic->period*traffic->packet.time <= (double) now) )
	  {
	    traffic->numCellsLeft = traffic->packet.length;
	  }

	if( traffic->numCellsLeft )
	  {
	    vci = traffic->packet.dst+traffic->offset;
	    output = vci % aSwitch->numOutputs;
	    if(debug_traffic) 
	      printf("Switch %d,  Input %d, has cell for %d\n", 
		     aSwitch->switchNumber, input, traffic->packet.dst);
	    aCell = createCell(vci);	
	    traffic->numCellsGenerated++;
	    traffic->numCellsLeft--;

	    if( now%10000 == 0 )
	      traffic->offset++;
	
	    /* Execute the switch inputAction to accept cell */
	    (aSwitch->inputAction)(INPUTACTION_EXEC, aSwitch, input, aCell);
	  }

	if( !traffic->numCellsLeft )
	  {
	    /* Read time of next packet. */
	    if( readPacket(traffic->fd, &traffic->packet) == EOF )
	      {
		return(STOP_SIMULATION);
	      }
	    /*
	      printf("Next packet: ");
	      writePacket(stdout, traffic);
	      */
	  }

	break;
      }
    case TRAFFIC_END:
      if( debug_traffic)
	printf("		TRAFFIC_END: ");
      traffic = (TraceTraffic *)aSwitch->inputBuffer[input]->traffic;
      remoteClose(traffic->fd);
      break;
    case REPORT_TRAFFIC_STATS:
      {
	traffic = (TraceTraffic *)aSwitch->inputBuffer[input]->traffic;
	printf("  %d  tracePacketRemote  %lf\n", input,
	       (double)traffic->numCellsGenerated/(double)now);
	break;
      }
    }

  return(0);
}

/* Read packet from trace file */
static int
readPacket(fd, packet)
  int fd;
struct TracePacket *packet;
{
  return(remoteRead(fd, (char *) packet, sizeof(struct TracePacket)));
}

static int
writePacket(fp, traffic)
  FILE *fp;
TraceTraffic *traffic;
{
  printf("Time: %lf Numcells: %lu Remaining: %lu VCI: 0x%lx\n",
	 traffic->packet.time, traffic->packet.length,
	 traffic->numCellsLeft, traffic->packet.dst);
}
