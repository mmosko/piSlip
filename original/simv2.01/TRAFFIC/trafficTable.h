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



/* Traffic Model Table */
extern int     bernoulli_iid_uniform();
extern int     bernoulli_iid_nonuniform();
extern int     bursty();
extern int     keepfull();
extern int     trace();
extern int     tracePacket();
extern int     periodicTrace();
extern int	packet();
extern int	vcpacket();

char bernoulli_uniform_desc[] =  "Bernoulli arrivals, iid, destinations uniformly distributed over all outputs, UCAST or MCAST";
char bernoulli_nonuniform_desc[] =  "Bernoulli arrivals, iid, destinations defined by array of utilizations";
char bursty_desc[] = "Bursts of cells in busy-idle periods, destinations uniformly distributed cell by cell or burst-by-burst over all outputs";
char keepfull_desc[] =  "Always keep input-output buffer full according to nonuniform traffic pattern";
char trace_desc[] =  "Trace driven from a file of <time,vci> cells";
char tracePacket_desc[] =  "Trace driven from a file of <time,destination,length> packets";
char periodicTrace_desc[] =  "Trace driven from a file: one file for whole switch, connect to any one input";
char packet_desc[] = "Bursty traffic with packet SAR information";
char vcpacket_desc[] = "Bursty traffic with packet SAR and VC multiplexing for cell interfaces";


struct trafficModels {
	char *name;
	char *description;
	int (*func)();
} trafficModelTable[] = {
    {"bernoulli_iid_uniform", bernoulli_uniform_desc, bernoulli_iid_uniform},
    {"bernoulli_iid_nonuniform", bernoulli_nonuniform_desc, bernoulli_iid_nonuniform},
    {"bursty", bursty_desc, bursty},
    {"keepfull", keepfull_desc, keepfull},
    {"trace", trace_desc, trace},
    {"tracePacket", tracePacket_desc, tracePacket},
    {"periodicTrace", periodicTrace_desc, periodicTrace},
    {"packet", packet_desc, packet},
    {"vcpacket", vcpacket_desc, vcpacket},
};

int NUMTRAFFICMODELS = (sizeof(trafficModelTable) / sizeof(trafficModelTable[0]));

#define ALLTRAFFICMODELS(a,b,c,d,e) { int ii; \
                                 for(ii=0; ii<NUMTRAFFICMODELS; ii++) \
                                 { (trafficModelTable[ii].func)(a,b,c,d,e); } }

