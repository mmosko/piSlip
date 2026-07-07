# piSlip

This paper examines input/output buffered crossbar switches under combined packet and cell data. Our switch architecture
uses input buffering with Virtual Output Queues to avoid Head of Line Blocking. The switch fabric is a crossbar with no
speedup. We use a modified iSlip `[Mc95]` crossbar scheduler geared towards packet data, called piSlip. Cell ports are
largely unmodified from standard iSlip behavior. For packet output ports, we introduce changes to the “grant pointer”
which minimizes output latency caused by packet reassembly. Our model uses several output states, including packet
cut-through. From simulation results, we show that piSlip with virtual cut-through offers latency characteristics
significantly better than unmodified iSlip with similar packet port interfaces. Simulation further shows that piSlip and
iSlip have similar maximum and average buffering requirements.

This work was originall done in June, 1999.

`[Mc95]`    McKeown, N. Scheduling Algorithms for Input-Queued Cell Swithces. PhD Thesis, UC Berkeley, 1995.