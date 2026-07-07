#!/usr/bin/perl

$scount = 0;
%assoc = ("");

@Maxs = (4, 15, 21);
@Avgs = (1, 18, 24, 26, 27, 28, 29, 30, 31, 32, 33);
@Stds = (2, 19, 25, 34);

while ($line = <STDIN> ) {

	@cols = split(/,/, $line);
	$tag = $cols[0];
	$tag =~ tr/\t //d;
	$tag = substr($tag, index($tag, "-"));
	#print "tag: ", $tag, "\n";
	
	$series = $assoc{$tag};
	#print "series: ", $series, "\n";
	if( $series == "" ) {
		$scount++;
		$assoc{$tag} = $scount;
		$series = $scount;
	}

	# compute the maximums
	foreach $m (@Maxs) {
		$E = $cols[$m];
		#print "Max value $m = $E\n";
		if( $E > $data_max[$series][$m] ) {
			$data_max[$series][$m] = $E
		}
	}

	# compute the averages
	foreach $m (@Avgs) {
		$E = $cols[$m];
		#print "Avg value $m = $E\n";
		$data_sum[$series][$m] += $E;
		$data_sqr[$series][$m] += $E * $E;
		$data_cnt[$series][$m]++;
	}

	# compute variances of samples
	# extract the 2nd moment from Std. Dev.
	foreach $m (@Stds ) {
		$v = $cols[$m] * $cols[$m] + ($cols[$m - 1] * $cols[$m - 1]);
		$data_var[$series][$m] += $v;
	}
}

#@labels = ("1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "all");
@labels = ("1");

print "Series, Inbuf Max, VOL Max, Cell Max, ";
print "Inbuf Sum, Inbuf Avg, Inbuf Var, Inbuf Cnt, ";
print "VOL Sum, VOL Avg, VOL Var, VOL Cnt, ";
print "Cell Sum, Cell Avg, Cell Var, Cell Cnt, ";
print "QO Sum, QO Avg, QO Var, QO Cnt, ";
print "Idle Sum, Idle Avg, Idle Var, Idle Cnt, ";
print "CT Sum, CT Avg, CT Var, CT Cnt, ";
print "CTL Sum, CTL Avg, CTL Var, CTL Cnt, ";
print "Q Sum, Q Avg, Q Var, Q Cnt, ";
print "QL Sum, QL Avg, QL Var, QL Cnt, ";
print "Total Sum, Total Avg, Total Var, Total Cnt, ";
print "Lat Sum, Lat Avg, Lat Var, Lat Cnt, ";
print "InBuf Var Samp, VOL Var Samp, Cell Var Samp, Lat Var Samp";
print "\n";


foreach $series (keys(%assoc)) {
	#print "Series: ", $series, "\n";
	$index = $assoc{ $series };

	print "'" . $series . "', ";

	# dump the maximums
	foreach $m (@Maxs) {
		print $data_max[$index][$m] . ", ";
	}
	
	foreach $m (@Avgs) {
		$c = $data_cnt[$index][$m];
		$s = $data_sum[$index][$m];

		# This is the variance of the means
		if( $c > 0 ) {
			$mean = $s / $c;
			$var  = $data_sqr[$index][$m] / $c - $mean * $mean;
			printf("%12.9f, %12.9f, %12.9f, %12.9f, ", $s, $mean, $var, $c);
		} else {
			printf("%12.9f, %12.9f, %12.9f, %12.9f, ", $s, 0, 0, $c);
		}
	}

	# compute variance of sample
	foreach $m (@Stds) {
		$c = $data_cnt[$index][$m - 1];
		$s = $data_sum[$index][$m - 1];

		if( $c > 0 ) {
			$mean = $s / $c;
			$v = $data_var[$index][$m] / $c - $mean * $mean;

			printf("%12.9f, ", $v);
		} else {
			printf("0.0, ");
		}

	}

	print "\n";
}
