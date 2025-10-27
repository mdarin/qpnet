#ifndef PlaceStatisticsRecord_h__
#define PlaceStatisticsRecord_h__

#include <QReadWriteLock>

#include <QFile>
#include <QByteArray>

#include <boost/accumulators/accumulators.hpp>
#include <boost/accumulators/statistics/stats.hpp>
#include <boost/accumulators/statistics/mean.hpp>
#include <boost/accumulators/statistics/weighted_mean.hpp>
#include <boost/accumulators/statistics/min.hpp>
#include <boost/accumulators/statistics/max.hpp>
#include <boost/accumulators/statistics/weighted_density.hpp>
#include <boost/accumulators/statistics/weighted_p_square_cumul_dist.hpp>
#include <boost/accumulators/statistics/weighted_variance.hpp>
using namespace boost::accumulators;

#include "StatisticsTypes.h"
#include "StatisticsSettings.h"
#include "IStatisticsProvider.h"

class QReadWriteLock;

class StatisticsRecord : public IStatisticsProvider
{
public:
	StatisticsRecord(void);
	~StatisticsRecord(void);
	StatisticsRecord(const StatisticsRecord& other);
	StatisticsRecord& operator=(const StatisticsRecord& other);

	void setSettings(const StatisticsSettings& settings);///< ������ ��������� ����� ����������. @warning ���������� ��� ������!
	const StatisticsSettings& settings() const;
	void reset();	///< �������� ����������, �������� ���������

	int min() const;
	int max() const;
	double mean() const;				///< ������� �������� - �������������� ��������.
	double stdDeviation() const;		///< ��������������������� ����������. 
	THistogram probDensity() const;	///< ����������� ��������� �����������.
	THistogram cumulativeDistribution() const;///< ������� �������������.

private:
	// TODO: замените на constexpr.
	// static constexpr int DENSITY_BINS = 20;
	// static constexpr int CUM_DISTRIB_CELLS = 30;
	static const int DENSITY_BINS = 20;		///< ����� �������� � ����������� ��������� �������������
	static const int CUM_DISTRIB_CELLS = 30;///< ����� ��������� � ������� ������� �������������
	//http://www.boost.org/doc/libs/1_55_0/doc/html/accumulators/user_s_guide.html#accumulators.user_s_guide.the_statistical_accumulators_library.mean
	//��� ������������� lazy ���������� ������ ��� � int �� qint64
	typedef accumulator_set<int, stats<	tag::mean(immediate),		//�������
										tag::min,					//�������
										tag::max,					//��������
										tag::variance(immediate),	//���������
										droppable<tag::p_square_cumulative_distribution>	//������� �������������. ������� ������� ������������������!
																						>, int > TGeneralAccumulator;

	// ��������� ����������� ��� ��������� �����������, ��� ��� ��� ������� min/max �������
	// ��� ����� �������� ���� ��� ��������� ��������, ������� ������� ������ ������ �������������
	typedef accumulator_set<int, stats<tag::density>, int> TDensityAccumulator;

protected:
	qint64 m_stepUpdated;	///< ����� ����� ��� ������� ��������
	
	TGeneralAccumulator m_genAcc;	///< ����������� ���������� (�������, ��������, �������, ���������, ������� �������������)
	TDensityAccumulator m_densAcc;	///< ����������� ��������� �����������
	
	StatisticsSettings m_settings;	///< ���������, �� ������� ���������� ����������

	mutable QReadWriteLock m_lock;

	virtual void doReset() = 0;
	void appendHistoryRecord(const QString& record);

private:
	QFile m_historyFile;
	QByteArray m_historyBuffer;
	static const int m_historyBufferReserveSize = 2000000;
};
#endif // PlaceStatisticsRecord_h__
