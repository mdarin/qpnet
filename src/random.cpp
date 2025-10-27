#include <cstdlib>
#include <cmath>
#include <QtCore/qmath.h>
#include "random.h"

#include <boost/random/uniform_smallint.hpp>
#include <boost/random/uniform_int_distribution.hpp>
#include <boost/random/normal_distribution.hpp>
#include <boost/random/exponential_distribution.hpp>

Distribution* Distribution::create(Type t, QObject* parent)
{
	Distribution* d;
	switch (t)
	{
		case Distribution::uniform:
			d = new DistributionUniform;
		break;
		case Distribution::normal:
			d = new DistributionNormal;
		break;
		case Distribution::exponential:
			d = new DistributionExponential;
		break;
		default:
			d = new DistributionNone;
		break; 	
	}
	d->setParent(parent);
	return d;
}
int DistributionNone::execute()
{
	return value;
}
DistributionUniform::DistributionUniform() : min(1), max(1)
{}
int DistributionUniform::execute()
{
	boost::random::uniform_int_distribution<> dist(min, max);
	return dist(RandomGenerator::gen());
}
DistributionNormal::DistributionNormal(): m(1), sigma(0)
{
	
}
int DistributionNormal::execute()
{
	boost::random::normal_distribution<> dist(m, sigma);
	double result;
	while((result = dist(RandomGenerator::gen())) < 0.0);
	return result;
}
DistributionExponential::DistributionExponential() : rate(1.0)
{}
int DistributionExponential::execute()
{
	boost::random::exponential_distribution<> dist(rate);
	return dist(RandomGenerator::gen());
}
