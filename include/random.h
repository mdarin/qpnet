#ifndef RANDOM_H_
#define RANDOM_H_

#include <QObject>
#include <QDateTime>

#include <boost/random/mersenne_twister.hpp>

class RandomGenerator
{
public:
	static boost::random::mt11213b& gen()
	{
		// с целью отладки можно задать здесь константный инициализатор генератора, чтобы последовательность была каждый раз одной и той же
		static boost::random::mt11213b _gen(QDateTime::currentMSecsSinceEpoch()%UINT_MAX);
		return _gen;
	}

private:
	RandomGenerator();
};

//Базовый класс для распределений
class Distribution : public QObject
{
	Q_OBJECT
	Q_ENUMS(Type)
public:
	enum Type {none, uniform, normal, exponential};
	//функция возвращает случайное значение
	virtual int execute() = 0;
	static Distribution* create(Type, QObject*);
signals:
	void changed();
};
//Возвращает всегда одно и тоже заданное число
class DistributionNone : public Distribution
{
	Q_OBJECT
	Q_PROPERTY(int value READ getValue WRITE setValue USER true)
public:
	DistributionNone() : value(1)
	{}
	int execute();
	inline int getValue()
	{return value;}
	inline void setValue(int v)
	{
		value = v;
		emit changed();
	}
private:
	int value;
};
//Равномерное распределение
class DistributionUniform : public Distribution
{
	Q_OBJECT
	Q_PROPERTY(uint min READ getMin WRITE setMin USER true)
	Q_PROPERTY(uint max READ getMax WRITE setMax USER true)
public:
	DistributionUniform();
	int execute();
	inline unsigned int getMin()
	{return min;}
	inline void setMin(int v)
	{
		min = v;
		if (min > max)
			max = min;
		emit changed();
	}
	inline unsigned int getMax()
	{return max;}
	inline void setMax(int v)
	{
		max = v;
		if (max < min)
			min = max;
		emit changed();
	}
	
private:
	unsigned int min;
	unsigned int max;
};
class DistributionNormal : public Distribution
{
	Q_OBJECT
	Q_PROPERTY(double m READ getM WRITE setM USER true)
	Q_PROPERTY(double sigma READ getSigma WRITE setSigma USER true)
public:
	DistributionNormal();
	int execute();
	inline double getM()
	{return m;}
	inline void setM(double v)
	{
		m = v;
		emit changed();
	}
	inline double getSigma()
	{return sigma;}
	inline void setSigma(double v)
	{
		sigma = (v>=0) ? v : -1*v;
		emit changed();
	}
private:
	double m;
	double sigma;
};

class DistributionExponential : public Distribution
{
	Q_OBJECT
	Q_PROPERTY(double m READ getM WRITE setM USER true)
public:
	DistributionExponential();
	int execute();
	inline double getM()
	{return 1.0/rate;}
	inline void setM(double v)
	{
		if(!qFuzzyIsNull(v))
		{
			rate = 1.0/v;
			emit changed();
		}
	}
private:
	double rate;
};

#endif /*RANDOM_H_*/
