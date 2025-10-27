#include "StatisticsRecord.h"
#include <QtCore/qmath.h>
#include <QReadWriteLock>
#include <QString>
#include <QMessageBox>

#include <QApplication>

// Определения статических констант
const int StatisticsRecord::DENSITY_BINS;
const int StatisticsRecord::CUM_DISTRIB_CELLS;

StatisticsRecord::StatisticsRecord(void)
: m_stepUpdated(-1)
, m_genAcc(		tag::weighted_p_square_cumulative_distribution::num_cells =	CUM_DISTRIB_CELLS )
, m_densAcc(	tag::weighted_density::cache_size = 10000,
				tag::weighted_density::num_bins = DENSITY_BINS	)
{
}

StatisticsRecord::~StatisticsRecord(void)
{
	if(m_historyFile.isOpen() && m_historyBuffer.size()) m_historyFile.write(m_historyBuffer);
	m_historyFile.close();
}

StatisticsRecord::StatisticsRecord(const StatisticsRecord& other)
: m_stepUpdated(other.m_stepUpdated)
, m_genAcc(other.m_genAcc)
, m_densAcc(other.m_densAcc)
, m_settings(other.m_settings)
, m_historyBuffer(other.m_historyBuffer)
{
	m_historyFile.setFileName(other.m_historyFile.fileName());
	if(other.m_historyFile.isOpen()) m_historyFile.open(other.m_historyFile.openMode());
}

StatisticsRecord& StatisticsRecord::operator=(const StatisticsRecord& other)
{
	m_stepUpdated = other.m_stepUpdated;
	m_genAcc = other.m_genAcc;
	m_densAcc = other.m_densAcc;
	m_settings = other.m_settings;
	m_historyFile.close();
	m_historyFile.setFileName(other.m_historyFile.fileName());
	if(other.m_historyFile.isOpen()) m_historyFile.open(other.m_historyFile.openMode());
	m_historyBuffer = other.m_historyBuffer;
	return *this;
}

void StatisticsRecord::setSettings(const StatisticsSettings& settings)
{
	m_settings = settings;
	reset();
}

const StatisticsSettings& StatisticsRecord::settings() const
{
	return m_settings;
}

void StatisticsRecord::reset()
{
	QWriteLocker l(&m_lock);
	m_stepUpdated = -1;

	//������������ ����������� ����� ����������
	m_genAcc = TGeneralAccumulator( tag::weighted_p_square_cumulative_distribution::num_cells =	m_settings.cumulativeDistributionCellsCount );
	//���� ���� ������� ������������� �� �������� - �������� ��������������� �����������
	if(!m_settings.collectCumulativeDistribution) m_genAcc.drop<tag::p_square_cumulative_distribution>();

	//������������ ����������� ��������� ����������� � ����������� �� �������� ������ ����������
	if(m_settings.densityMinMaxDetermination == StatisticsSettings::MinMaxAuto)
	{
		//���� ������� ������������ �� ������ �����, ������� ������ ����
		m_densAcc = TDensityAccumulator(	tag::weighted_density::cache_size = m_settings.densityAutoMinMaxSteps,
											tag::weighted_density::num_bins = m_settings.densityBinsCount			);
	}
	else if(m_settings.densityMinMaxDetermination == StatisticsSettings::MinMaxManual)
	{
		//���� ������� �������� �������, ������� ������ ���� 2 � ��������� ��������� �������� � �����������
		int numSamples = m_settings.densityManualMax-m_settings.densityManualMin;
		//��� ��� ������������� ����������, ����� �������� �� ������ ��������� ����� ��������� ��������
		int binCount = qMin(numSamples, m_settings.densityBinsCount);
		m_densAcc = TDensityAccumulator(	tag::weighted_density::cache_size = 2,
											tag::weighted_density::num_bins = binCount	);
		m_densAcc(m_settings.densityManualMin, weight = 0);
		m_densAcc(m_settings.densityManualMax, weight = 0);
	}

	if(m_historyFile.isOpen() && m_historyBuffer.size()) m_historyFile.write(m_historyBuffer);
	m_historyFile.close();
	m_historyBuffer.resize(0);
	if(m_settings.collectHistory)
	{
		m_historyBuffer.reserve(m_historyBufferReserveSize);
		m_historyFile.setFileName(m_settings.historyFileName);
		m_historyFile.open(QIODevice::WriteOnly | QIODevice::Truncate);
	}

	doReset();
}

int StatisticsRecord::min() const
{
	QReadLocker l(&m_lock);
	return extract::min(m_genAcc);
}

int StatisticsRecord::max() const
{
	QReadLocker l(&m_lock);
	return extract::max(m_genAcc);
}

double StatisticsRecord::mean() const
{
	QReadLocker l(&m_lock);
	return extract::mean(m_genAcc);
}

double StatisticsRecord::stdDeviation() const
{
	QReadLocker l(&m_lock);
	//�������������������� ���������� - ����������� ������ �� ���������
	return qSqrt(extract::variance(m_genAcc));
}

THistogram StatisticsRecord::probDensity() const
{
	QReadLocker l(&m_lock);
	return extract::density(m_densAcc);
}

THistogram StatisticsRecord::cumulativeDistribution() const
{
	QReadLocker l(&m_lock);
	return extract::p_square_cumulative_distribution(m_genAcc);
}

void StatisticsRecord::appendHistoryRecord(const QString& record)
{
	m_historyBuffer.append(record);
	if(m_historyBuffer.size() > m_historyBufferReserveSize-100)
	{
		m_historyFile.write(m_historyBuffer);
		m_historyBuffer.resize(0);
		m_historyBuffer.reserve(m_historyBufferReserveSize);
	}}
