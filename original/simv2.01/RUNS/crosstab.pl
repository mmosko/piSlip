#!/usr/bin/perl

$scount = 0;
%assoc = ("");

print "Label, ";
print "InBuf Avg, InBuf Std, InBuf Num, InBuf Max, ";
print "InLat Avg, InLat Std, InLat Num, ";
print "OutLat Avg, OutLat Std, OutLat Num, ";
print "SwLat Avg, SwLat Std, SwLat Num, ";
print "VOL Cnt, VOL Max, VOL Sum, VOL sum2, VOL Avg, VOL Std, ";
print "Cell Cnt, Cell Max, Cell Sum, Cell sum2, Cell Avg, Cell Std, ";
print "QO, Idle, CT, CTL, Q, QL, Sar Cnt, ";
print "Lat Avg, Lat Std, Lat Cnt";
print "\n";

while ($line = <STDIN> ) {
	chop($line);

	@cols = split(/[ ]+/, $line);
	if( $line =~ "\.\./sim" ) {
		$vals[0] = $line;
	}

	if( $line =~ "X   X" ) {
		# vals 1 - 4
		for( $i = 0; $i < 4; $i++ ) {
			$vals[1 + $i] = $cols[3 + $i];
		}
	}

	if( $line =~ "Input Latency:" ) {
		# vals 5 - 7
		for( $i = 0; $i < 3; $i++ ) {
			$vals[5 + $i] = $cols[3 + $i];
		}
	}

	if( $line =~ "Output Latency:" ) {
		# vals 8 - 10
		for( $i = 0; $i < 3; $i++ ) {
			$vals[8 + $i] = $cols[3 + $i];
		}
	}

	if( $line =~ "Switch Latency:" ) {
		# vals 11 - 13
		for( $i = 0; $i < 3; $i++ ) {
			$vals[11 + $i] = $cols[3 + $i];
		}
	}

	if( $line =~ "VOL all" ) {
		# vals 14 - 19
		for( $i = 0; $i < 7; $i++ ) {
			$vals[14 + $i] = $cols[3 + $i];
		}
	}

	if( $line =~ "Cell all" ) {
		# vals 20 - 25
		for( $i = 0; $i < 7; $i++ ) {
			$vals[20 + $i] = $cols[3 + $i];
		}
	}
	if( $line =~ "Total SAR" ) {
		# vals 26 - 32
		for( $i = 0; $i < 8; $i++ ) {
			$vals[26 + $i] = $cols[3 + $i];
		}
	}

	if( $line =~ "Total Latency over" ) {
		# vals 33 - 35
		for( $i = 0; $i < 3; $i++ ) {
			$vals[33 + $i] = $cols[5 + $i];
		}
	}
}

for( $i = 0; $i < 36; $i++ ) {
	print $vals[$i] . ", ";
}

print "\n";

exit;

