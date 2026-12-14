// license:BSD-3-Clause
// copyright-holders:vdmkenny
// Writes the pulses of a simulated 3 x 3 inch NaI(Tl) detector with a point source, one line a pulse: seconds volts.
#include "nai3x3_mc.h"
#include "nai3x3_data.ipp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

static int usage()
{
	std::fprintf(stderr,
			"usage: naisim [options]\n"
			"  --source NAME     nuclide (default Cs-137); --list shows them\n"
			"  --activity BQ     activity of the source in becquerel (default 37000, which is 1 microcurie)\n"
			"  --seconds S       length of the measurement (default 60)\n"
			"  --full-scale MEV  energy that gives a pulse of 8 V (default 2.048)\n"
			"  --absorber        put the 1.18 g/cm2 beryllium beta absorber in front of the detector\n"
			"  --seed N          seed of the random numbers (default 1)\n"
			"  --realtime        write each pulse at its time\n"
			"  --list            list the nuclides\n");
	return 1;
}

int main(int argc, char *argv[])
{
	unsigned source = 0;
	double activity = 3.7e4;
	double seconds = 60.0;
	double full_scale = 2.048;
	bool absorber = false;
	bool realtime = false;
	unsigned long long seed = 1;

	for (int i = 1; i < argc; i++)
	{
		const bool more = i + 1 < argc;
		if (!std::strcmp(argv[i], "--list"))
		{
			for (unsigned n = 0; n < nai3x3_monte_carlo::nuclides(); n++)
				std::printf("%s\n", nai3x3_monte_carlo::nuclide_data(n).name);
			return 0;
		}
		else if (!std::strcmp(argv[i], "--source") && more)
		{
			i++;
			for (source = 0; source < nai3x3_monte_carlo::nuclides(); source++)
				if (!std::strcmp(argv[i], nai3x3_monte_carlo::nuclide_data(source).name))
					break;
			if (source == nai3x3_monte_carlo::nuclides())
			{
				std::fprintf(stderr, "naisim: no nuclide %s\n", argv[i]);
				return 1;
			}
		}
		else if (!std::strcmp(argv[i], "--activity") && more)
			activity = std::atof(argv[++i]);
		else if (!std::strcmp(argv[i], "--seconds") && more)
			seconds = std::atof(argv[++i]);
		else if (!std::strcmp(argv[i], "--full-scale") && more)
			full_scale = std::atof(argv[++i]);
		else if (!std::strcmp(argv[i], "--seed") && more)
			seed = std::strtoull(argv[++i], nullptr, 10);
		else if (!std::strcmp(argv[i], "--absorber"))
			absorber = true;
		else if (!std::strcmp(argv[i], "--realtime"))
			realtime = true;
		else
			return usage();
	}
	if (activity <= 0.0 || seconds <= 0.0 || full_scale <= 0.0)
		return usage();

	nai3x3_monte_carlo model;
	model.seed(seed);

	// photons a second towards the face of the crystal
	const double rate = activity * nai3x3_monte_carlo::photons(source) * nai3x3_monte_carlo::face_fraction();
	std::printf("# %s, %g Bq at 10 cm, 3 x 3 inch NaI(Tl), 8 V at %g MeV%s\n", nai3x3_monte_carlo::nuclide_data(source).name,
			activity, full_scale, absorber ? ", beryllium absorber" : "");

	const auto start = std::chrono::steady_clock::now();
	double time = 0.0;
	for (;;)
	{
		time += model.interval(rate);
		if (time > seconds)
			break;
		const double left = model.detect(model.emit(source), absorber);
		if (left <= 0.0)
			continue;
		if (realtime)
			std::this_thread::sleep_until(start + std::chrono::duration<double>(time));
		std::printf("%.9f %.5f\n", time, model.broaden(left) / full_scale * 8.0);
		if (realtime)
			std::fflush(stdout);
	}
	return 0;
}
