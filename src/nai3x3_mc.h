// license:BSD-3-Clause
// copyright-holders:vdmkenny
/***************************************************************************

    Monte Carlo model of a 3 x 3 inch NaI(Tl) scintillation detector

    Follows each photon of a point source through the crystal and gives
    the energy it leaves there.

    The detector and the geometry are those of R. L. Heath's catalogue
    (Scintillation Spectrometry Gamma-Ray Spectrum Catalogue, IDO-16880,
    2nd edition, 1964; reissue of 1997), so that its measured spectra,
    peak-to-total ratios and resolution can be used as the reference:

    * a bare cylinder of NaI(Tl), 3 inches in diameter and 3 inches
      long, in a can of 0.005 inch aluminium;
    * a point source on the axis, 10 cm from the face;
    * for sources with beta rays, an absorber of 1.18 g/cm2 beryllium.

    The photon interacts by photoelectric absorption, incoherent
    scattering and pair production, at the rates of NIST's XCOM tables.

    * Photoelectric absorption leaves the photon's energy at that place.
      A vacancy in the K shell of iodine gives a K X-ray with the
      fluorescence yield, and the X-ray is followed like any photon. The
      rest of the atom's energy stays.
    * Incoherent scattering takes its angle from the Klein-Nishina
      formula for a free electron at rest, sampled as in J. C. Butcher
      and H. Messel, Nucl. Phys. 20 (1960) 15. The electron's energy
      stays.
    * Pair production leaves the photon's energy less two electron
      masses. The positron annihilates at the same place into two
      photons of 511 keV in opposite directions, which are followed.

    The energy left by a photon is spread with a normal distribution of
    the width measured by Heath for his detector 3x3-2.

    Known issues:
    * Electrons and positrons leave their energy where they are made:
      no escape of electrons or bremsstrahlung from the crystal. This
      matters at a few MeV.
    * Coherent scattering in the crystal is left out.
    * The electron's binding is left out of the scattering angle (no
      Doppler broadening).
    * A photon that interacts in the can or the beta absorber is lost;
      it is not followed. The reflector (0.005 inch of sprayed alumina)
      and the air are left out.
    * Nothing surrounds the detector: no backscatter peak, no X-rays of
      a shield, no background, no bremsstrahlung of the beta rays and no
      annihilation in flight.
    * The photons of one decay are emitted one by one, so there are no
      coincidence sum peaks.
    * The light output is taken as proportional to the energy.
    * The resolution below 0.109 MeV and above 2.78 MeV continues the
      slope of the nearest two measured points.

***************************************************************************/

#ifndef NAI3X3_MC_H
#define NAI3X3_MC_H

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>


class nai3x3_monte_carlo
{
public:
	template <typename T>
	struct table
	{
		const T *rows;
		unsigned count;
	};

	struct line
	{
		double energy;      // MeV
		double intensity;
	};

	struct nuclide
	{
		const char *name;
		table<line> lines;  // intensity: photons in 100 decays
	};

	struct cross_section
	{
		double energy;
		double incoherent;
		double photoelectric;
		double pair;
		double kshell;
	};

	struct attenuation
	{
		double energy;
		double total;
	};

	nai3x3_monte_carlo() { seed(1); }

	// random numbers: xoshiro256++ (D. Blackman and S. Vigna), seeded through splitmix64
	void seed(std::uint64_t value)
	{
		for (std::uint64_t &s : m_state)
		{
			value += 0x9e3779b97f4a7c15U;
			std::uint64_t z = value;
			z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9U;
			z = (z ^ (z >> 27)) * 0x94d049bb133111ebU;
			s = z ^ (z >> 31);
		}
	}
	std::uint64_t *state() { return m_state; }

	// a number above 0 and below 1
	double uniform()
	{
		const std::uint64_t result = rotl(m_state[0] + m_state[3], 23) + m_state[0];
		const std::uint64_t t = m_state[1] << 17;
		m_state[2] ^= m_state[0];
		m_state[3] ^= m_state[1];
		m_state[1] ^= m_state[2];
		m_state[0] ^= m_state[3];
		m_state[2] ^= t;
		m_state[3] = rotl(m_state[3], 45);
		return (double(result >> 11) + 0.5) * (1.0 / 9007199254740992.0);
	}

	// the time to the next event of a Poisson process
	double interval(double rate) { return -std::log(uniform()) / rate; }

	static unsigned nuclides() { return s_nuclides.count; }
	static const nuclide &nuclide_data(unsigned index) { return s_nuclides.rows[index]; }

	// the part of all directions that meets the face of the crystal
	static double face_fraction() { return 0.5 * (1.0 - DISTANCE / std::hypot(DISTANCE, RADIUS)); }

	// photons in one decay
	static double photons(unsigned index)
	{
		const table<line> &lines = s_nuclides.rows[index].lines;
		double sum = 0.0;
		for (unsigned i = 0; i < lines.count; i++)
			sum += lines.rows[i].intensity;
		return sum / 100.0;
	}

	// the energy of one photon of a nuclide
	double emit(unsigned index)
	{
		return pick(s_nuclides.rows[index].lines);
	}

	// FWHM in percent
	static double resolution(double energy)
	{
		unsigned i = 0;
		while (i < s_resolution.count - 2 && energy >= s_resolution.rows[i + 1].energy)
			i++;
		const line &a = s_resolution.rows[i];
		const line &b = s_resolution.rows[i + 1];
		return a.intensity * std::pow(energy / a.energy, std::log(b.intensity / a.intensity) / std::log(b.energy / a.energy));
	}

	// the pulse height, as an energy, for an energy left in the crystal
	double broaden(double energy)
	{
		// FWHM = 2 sqrt(2 ln 2) sigma
		const double sigma = resolution(energy) / 100.0 * energy / 2.3548200450309493;
		const double normal = std::sqrt(-2.0 * std::log(uniform())) * std::cos(2.0 * PI * uniform());
		return std::max(energy + sigma * normal, 0.0);
	}

	// Incoherent scattering of a photon of k electron masses by a free electron at rest: the part of the energy that
	// the scattered photon keeps, from the Klein-Nishina formula. The cosine of the angle is 1 - (1 - e) / (k e).
	double klein_nishina(double k)
	{
		const double least = 1.0 / (1.0 + 2.0 * k);
		const double a1 = -std::log(least);
		const double a2 = 0.5 * (1.0 - least * least);
		double e, t;
		do
		{
			if (uniform() * (a1 + a2) < a1)
				e = std::exp(-a1 * uniform());
			else
				e = std::sqrt(least * least + (1.0 - least * least) * uniform());
			t = (1.0 - e) / (k * e);
		} while (uniform() > 1.0 - e * t * (2.0 - t) / (1.0 + e * e));
		return e;
	}

	// The energy that a photon leaving the source towards the face of the crystal leaves in the crystal; 0 if none.
	double detect(double energy, bool absorber)
	{
		// a direction inside the cone of the face
		const double cosine = 1.0 - uniform() * (1.0 - DISTANCE / std::hypot(DISTANCE, RADIUS));
		const double sine = std::sqrt(1.0 - cosine * cosine);
		const double angle = 2.0 * PI * uniform();
		photon p;
		p.energy = energy;
		p.u = sine * std::cos(angle);
		p.v = sine * std::sin(angle);
		p.w = cosine;

		// the absorber and the can
		double thickness = CAN * ALUMINIUM_DENSITY * total(s_aluminium, energy);
		if (absorber)
			thickness += ABSORBER * total(s_beryllium, energy);
		if (uniform() >= std::exp(-thickness / cosine))
			return 0.0;

		// z is the depth below the face
		p.x = p.u * DISTANCE / cosine;
		p.y = p.v * DISTANCE / cosine;
		p.z = 0.0;

		double left = 0.0;
		photon second;
		bool pending = false;
		for (;;)
		{
			left += follow(p, second, pending);
			if (!pending)
				return left;
			p = second;
			pending = false;
		}
	}

	// dimensions in cm: 3 inches in diameter and length, the source at 10 cm (Heath, section on the standard geometry)
	static constexpr double RADIUS = 3.81;
	static constexpr double LENGTH = 7.62;
	static constexpr double DISTANCE = 10.0;

private:
	struct photon
	{
		double energy;
		double x, y, z;
		double u, v, w;
	};

	static constexpr double PI = 3.14159265358979323846;

	// electron rest energy in MeV (CODATA)
	static constexpr double ELECTRON = 0.51099895;

	// densities in g/cm3: sodium iodide (NIST ESTAR composition data) and aluminium (NIST X-ray mass attenuation tables)
	static constexpr double DENSITY = 3.667;
	static constexpr double ALUMINIUM_DENSITY = 2.699;

	// the can, 0.005 inch in cm, and the beta absorber in g/cm2 (Heath)
	static constexpr double CAN = 0.0127;
	static constexpr double ABSORBER = 1.18;

	// K fluorescence yield of iodine: xraylib's fluor_yield.dat, the table it calls "Recommended Hubbell"
	static constexpr double YIELD = 0.8819;

	static const table<cross_section> s_crystal;
	static const table<attenuation> s_aluminium;
	static const table<attenuation> s_beryllium;
	static const table<line> s_iodine_k;
	static const table<line> s_resolution;
	static const table<nuclide> s_nuclides;

	static std::uint64_t rotl(std::uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }

	// between two rows of a table, on logarithmic scales as the tables are meant to be read
	static double between(double x, double x0, double y0, double x1, double y1)
	{
		if (y0 <= 0.0 || y1 <= 0.0)
			return y0 + (y1 - y0) * (x - x0) / (x1 - x0);
		return y0 * std::pow(x / x0, std::log(y1 / y0) / std::log(x1 / x0));
	}

	// The row at or below an energy. An absorption edge has two rows of the same energy; the upper one is taken.
	template <typename T>
	static unsigned row(const table<T> &t, double energy)
	{
		unsigned low = 0;
		unsigned high = t.count - 1;
		while (high - low > 1)
		{
			const unsigned middle = (low + high) / 2;
			if (t.rows[middle].energy <= energy)
				low = middle;
			else
				high = middle;
		}
		return low;
	}

	static double total(const table<attenuation> &t, double energy)
	{
		const attenuation *const a = &t.rows[row(t, energy)];
		return between(energy, a[0].energy, a[0].total, a[1].energy, a[1].total);
	}

	// one line of a table, by intensity
	double pick(const table<line> &lines)
	{
		double sum = 0.0;
		for (unsigned i = 0; i < lines.count; i++)
			sum += lines.rows[i].intensity;
		double r = uniform() * sum;
		for (unsigned i = 0; i < lines.count - 1; i++)
		{
			if (r < lines.rows[i].intensity)
				return lines.rows[i].energy;
			r -= lines.rows[i].intensity;
		}
		return lines.rows[lines.count - 1].energy;
	}

	void isotropic(photon &p)
	{
		p.w = 2.0 * uniform() - 1.0;
		const double sine = std::sqrt(1.0 - p.w * p.w);
		const double angle = 2.0 * PI * uniform();
		p.u = sine * std::cos(angle);
		p.v = sine * std::sin(angle);
	}

	// turns the direction by an angle of the given cosine, to a random side
	void scatter(photon &p, double cosine)
	{
		const double sine = std::sqrt(std::max(1.0 - cosine * cosine, 0.0));
		const double angle = 2.0 * PI * uniform();
		const double c = std::cos(angle);
		const double s = std::sin(angle);
		const double root = std::sqrt(std::max(1.0 - p.w * p.w, 0.0));
		if (root < 1.0e-6)
		{
			p.u = sine * c;
			p.v = sine * s;
			p.w = (p.w < 0.0) ? -cosine : cosine;
		}
		else
		{
			const double u = p.u * cosine + sine * (p.u * p.w * c - p.v * s) / root;
			const double v = p.v * cosine + sine * (p.v * p.w * c + p.u * s) / root;
			p.w = p.w * cosine - sine * root * c;
			p.u = u;
			p.v = v;
		}
	}

	// Follows a photon until it is absorbed or leaves the crystal and gives the energy it left. Pair production
	// hands back the second annihilation photon.
	double follow(photon &p, photon &second, bool &pending)
	{
		double left = 0.0;
		for (;;)
		{
			// the tables start at 1 keV
			if (p.energy < s_crystal.rows[0].energy)
				return left + p.energy;

			const unsigned i = row(s_crystal, p.energy);
			const cross_section &a = s_crystal.rows[i];
			const cross_section &b = s_crystal.rows[i + 1];
			const double incoherent = between(p.energy, a.energy, a.incoherent, b.energy, b.incoherent);
			const double photoelectric = between(p.energy, a.energy, a.photoelectric, b.energy, b.photoelectric);
			const double pair = (p.energy > 2.0 * ELECTRON) ? between(p.energy, a.energy, a.pair, b.energy, b.pair) : 0.0;
			const double sum = incoherent + photoelectric + pair;

			const double path = -std::log(uniform()) / (DENSITY * sum);
			p.x += p.u * path;
			p.y += p.v * path;
			p.z += p.w * path;
			if (p.z < 0.0 || p.z > LENGTH || p.x * p.x + p.y * p.y > RADIUS * RADIUS)
				return left;

			const double r = uniform() * sum;
			if (r < photoelectric)
			{
				if (uniform() >= a.kshell * YIELD)
					return left + p.energy;

				// K X-ray of iodine
				const double xray = pick(s_iodine_k);
				left += p.energy - xray;
				p.energy = xray;
				isotropic(p);
			}
			else if (r < photoelectric + incoherent)
			{
				const double k = p.energy / ELECTRON;
				const double e = klein_nishina(k);
				left += p.energy * (1.0 - e);
				p.energy *= e;
				scatter(p, 1.0 - (1.0 - e) / (k * e));
			}
			else
			{
				left += p.energy - 2.0 * ELECTRON;
				p.energy = ELECTRON;
				isotropic(p);
				second = p;
				second.u = -p.u;
				second.v = -p.v;
				second.w = -p.w;
				pending = true;
			}
		}
	}

	std::uint64_t m_state[4];
};

#endif // NAI3X3_MC_H
