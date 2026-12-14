// Runs the Monte Carlo model of the 3 x 3 inch NaI(Tl) detector for detector.py.
//   detector kn K N             mean of the Klein-Nishina sampler for a photon of K electron masses
//   detector mono MEV N ABS     N photons of one energy: interacting and full-energy counts
//   detector spectrum I N ABS KEV  pulse height spectrum of nuclide I, N photons, KEV wide channels
#include "nai3x3_mc.h"
#include "nai3x3_data.ipp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

int main(int argc, char *argv[])
{
	nai3x3_monte_carlo mc;
	if (argc == 4 && !std::strcmp(argv[1], "kn"))
	{
		const double k = std::atof(argv[2]);
		const long n = std::atol(argv[3]);
		double sum = 0.0, square = 0.0;
		for (long i = 0; i < n; i++)
		{
			const double e = mc.klein_nishina(k);
			sum += e;
			square += e * e;
		}
		std::printf("%.6f %.6f\n", sum / n, square / n);
	}
	else if (argc == 5 && !std::strcmp(argv[1], "mono"))
	{
		const double energy = std::atof(argv[2]);
		const long n = std::atol(argv[3]);
		const bool absorber = std::atoi(argv[4]) != 0;
		long some = 0, full = 0, escape = 0, single = 0, twice = 0;
		for (long i = 0; i < n; i++)
		{
			const double left = mc.detect(energy, absorber);
			if (left > 0.0)
				some++;
			if (left > energy - 1.0e-6)
				full++;
			else if (left > energy - 0.0340 && left < energy - 0.0280)
				escape++;
			else if (std::fabs(left - (energy - 0.51099895)) < 1.0e-9)
				single++;
			else if (std::fabs(left - (energy - 2.0 * 0.51099895)) < 1.0e-9)
				twice++;
		}
		std::printf("%ld %ld %ld %ld %ld\n", some, full, escape, single, twice);
	}
	else if (argc == 6 && !std::strcmp(argv[1], "spectrum"))
	{
		const unsigned index = unsigned(std::atoi(argv[2]));
		const long n = std::atol(argv[3]);
		const bool absorber = std::atoi(argv[4]) != 0;
		const double width = std::atof(argv[5]) / 1000.0;
		std::vector<long> channels(4096, 0);
		for (long i = 0; i < n; i++)
		{
			const double left = mc.detect(mc.emit(index), absorber);
			if (left > 0.0)
			{
				const unsigned channel = unsigned(mc.broaden(left) / width);
				if (channel < channels.size())
					channels[channel]++;
			}
		}
		std::printf("# %s, %.4f photons a decay, face fraction %.6f\n", nai3x3_monte_carlo::nuclide_data(index).name,
				nai3x3_monte_carlo::photons(index), nai3x3_monte_carlo::face_fraction());
		for (long c : channels)
			std::printf("%ld\n", c);
	}
	else
		return 1;
	return 0;
}
